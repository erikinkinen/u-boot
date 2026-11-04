// SPDX-License-Identifier: GPL-2.0+
#include <asm/armv8/mmu.h>
#include <asm/global_data.h>
#include <asm/system.h>
#include <fdt_support.h>
#include <fdtdec.h>
#include <malloc.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/sizes.h>
#include "handoff.h"

DECLARE_GLOBAL_DATA_PTR;

/* Preserve the firmware FDT and initramfs above the initial kernel window. */
#define MT6789_UBOOT_TOP 0x44000000

static int reserve_firmware_memory(void *control, const void *firmware)
{
	int parent, node, index, ret;
	u64 address, size;

	for (index = 0; index < fdt_num_mem_rsv(firmware); index++) {
		ret = fdt_get_mem_rsv(firmware, index, &address, &size);
		if (ret)
			return ret;
		ret = fdt_add_mem_rsv(control, address, size);
		if (ret)
			return ret;
	}

	parent = fdt_path_offset(firmware, "/reserved-memory");
	if (parent < 0 && parent != -FDT_ERR_NOTFOUND)
		return parent;
	if (parent >= 0) {
		fdt_for_each_subnode(node, firmware, parent) {
			for (index = 0; ; index++) {
				address = fdtdec_get_addr_size_auto_parent(firmware,
									   parent, node, "reg",
									   index, &size, false);
				if (address == FDT_ADDR_T_NONE)
					break;
				ret = fdt_add_mem_rsv(control, address, size);
				if (ret)
					return ret;
			}
		}
	}

	/* Retain the original tree for diagnostics and firmware handoff data. */
	return fdt_add_mem_rsv(control, mt6789_firmware_fdt,
			       fdt_totalsize(firmware));
}

int ft_board_setup(void *blob, struct bd_info *bd)
{
	/* The OS uses its own tree, but must not allocate firmware-owned RAM. */
	return reserve_firmware_memory(blob, (void *)mt6789_firmware_fdt);
}

int fdtdec_board_setup(const void *fdt_blob)
{
	const void *firmware = (void *)mt6789_firmware_fdt;
	const void *reg;
	void *control;
	int node = -1, memory, length, ret, size, banks = 0;

	if (!firmware || fdt_check_header(firmware))
		return -EINVAL;
	if (fdt_address_cells(firmware, 0) != 2 ||
	    fdt_size_cells(firmware, 0) != 2)
		return -EINVAL;
	if (fdt_totalsize(firmware) > SZ_1M)
		return -E2BIG;
	ret = fdt_check_full(firmware, fdt_totalsize(firmware));
	if (ret)
		return ret;

	size = fdt_totalsize(fdt_blob) + fdt_totalsize(firmware) + SZ_4K;
	control = malloc(size);
	if (!control)
		return -ENOMEM;
	ret = fdt_open_into(fdt_blob, control, size);
	if (ret)
		goto free_control;
	memory = fdt_add_subnode(control, 0, "memory");
	if (memory < 0) {
		ret = memory;
		goto free_control;
	}
	ret = fdt_setprop_string(control, memory, "device_type", "memory");
	if (ret)
		goto free_control;
	while (true) {
		node = fdt_node_offset_by_prop_value(firmware, node, "device_type",
						     "memory", 7);
		if (node == -FDT_ERR_NOTFOUND)
			break;
		if (node < 0) {
			ret = node;
			goto free_control;
		}
		reg = fdt_getprop(firmware, node, "reg", &length);
		if (!reg || length <= 0 || length % (4 * sizeof(fdt32_t))) {
			ret = -EINVAL;
			goto free_control;
		}
		banks += length / (4 * sizeof(fdt32_t));
		if (banks > CONFIG_NR_DRAM_BANKS) {
			ret = -E2BIG;
			goto free_control;
		}
		ret = fdt_appendprop(control, memory, "reg", reg, length);
		if (ret)
			goto free_control;
	}
	if (!fdt_getprop(control, memory, "reg", NULL)) {
		ret = -EINVAL;
		goto free_control;
	}
	ret = reserve_firmware_memory(control, firmware);
	if (ret)
		goto free_control;
	gd->fdt_blob = control;
	return 0;

free_control:
	free(control);
	return ret;
}

int dram_init(void)
{
	return fdtdec_setup_mem_size_base_lowest();
}

int dram_init_banksize(void)
{
	phys_addr_t top = 0;
	int bank, ret;

	ret = fdtdec_setup_memory_banksize();
	if (ret)
		return ret;
	for (bank = 0; bank < CONFIG_NR_DRAM_BANKS; bank++) {
		phys_addr_t start = gd->dram[bank].start;
		phys_size_t size = gd->dram[bank].size;

		if (!size)
			continue;
		if (start < CONFIG_MTK_MEM_MAP_DDR_BASE_PHY || start + size < start)
			return -EINVAL;
		top = max_t(phys_addr_t, top, start + size);
	}
	if (top <= CONFIG_MTK_MEM_MAP_DDR_BASE_PHY)
		return -EINVAL;
	/* Caches are enabled after relocation, once all RAM banks are known. */
	mem_map[0].size = top - CONFIG_MTK_MEM_MAP_DDR_BASE_PHY;
	return 0;
}

u64 get_page_table_size(void)
{
	return SZ_128K;
}

phys_addr_t board_get_usable_ram_top(phys_size_t total_size)
{
	return min_t(phys_addr_t, gd->ram_top, 0x100000000ULL);
}

int arch_setup_dest_addr(void)
{
	gd->relocaddr = min_t(phys_addr_t, gd->relocaddr, MT6789_UBOOT_TOP);
	return 0;
}

void reset_cpu(void)
{
	psci_system_reset();
}

int print_cpuinfo(void)
{
	printf("CPU:   MediaTek MT6789\n");
	return 0;
}
