// SPDX-License-Identifier: GPL-2.0+
#include <asm/armv8/mmu.h>
#include <asm/global_data.h>
#include <asm/system.h>
#include <fdtdec.h>
#include <linux/libfdt.h>
#include <linux/errno.h>
#include <malloc.h>
#include "firmware.h"
#include <linux/kernel.h>
#include <linux/sizes.h>
#include <lmb.h>

DECLARE_GLOBAL_DATA_PTR;

/* Conservative low-RAM development window below the stock FDT at 0x47c80000. */
#define MT6877_UBOOT_TOP 0x44000000

int fdtdec_board_setup(const void *fdt_blob)
{
	const void *firmware = (void *)mt6877_firmware_fdt;
	void *control;
	u64 end;
	int ret, size;

	if (!firmware || (mt6877_firmware_fdt & 7) || fdt_check_header(firmware))
		return -EINVAL;
	if (fdt_totalsize(firmware) > MT6877_FDT_MAX_SIZE)
		return -E2BIG;
	end = mt6877_firmware_fdt + (u64)fdt_totalsize(firmware);
	if (end < mt6877_firmware_fdt)
		return -EOVERFLOW;
	if (mt6877_firmware_fdt < MT6877_UBOOT_TOP && end > 0x40000000)
		return -EINVAL;
	size = fdt_totalsize(fdt_blob) + fdt_totalsize(firmware) + SZ_4K;
	control = malloc(size);
	if (!control)
		return -ENOMEM;
	ret = fdt_open_into(fdt_blob, control, size);
	if (!ret)
		ret = mt6877_lk_import(control, firmware, mt6877_firmware_fdt);
	if (ret) {
		free(control);
		return ret;
	}
	gd->fdt_blob = control;
	return 0;
}

int ft_board_setup(void *blob, struct bd_info *bd)
{
	return mt6877_lk_reserve(blob, (void *)mt6877_firmware_fdt,
				mt6877_firmware_fdt);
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
	mem_map[0].size = top - CONFIG_MTK_MEM_MAP_DDR_BASE_PHY;
	return 0;
}

u64 get_page_table_size(void)
{
	return SZ_128K;
}

phys_addr_t board_get_usable_ram_top(phys_size_t total_size)
{
	return min_t(phys_addr_t, gd->ram_top, MT6877_UBOOT_TOP);
}

void lmb_arch_add_memory(void)
{
	/* Keep U-Boot allocations below the first firmware-owned TEE range. */
	lmb_add(0x40000000, 0x30000000);
}

void reset_cpu(void)
{
	psci_system_reset();
}

int print_cpuinfo(void)
{
	printf("CPU:   MediaTek MT6877 (stock LK chainload)\n");
	return 0;
}
