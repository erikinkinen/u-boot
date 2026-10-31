// SPDX-License-Identifier: GPL-2.0+
#include <asm/global_data.h>
#include <asm/system.h>
#include <fdtdec.h>
#include <linux/kernel.h>
#include <linux/sizes.h>

DECLARE_GLOBAL_DATA_PTR;

/* Keep relocation below the kernel and firmware log/reservation areas. */
#define MT6763_UBOOT_TOP 0x44000000

int dram_init(void)
{
	return fdtdec_setup_mem_size_base();
}

u64 get_page_table_size(void)
{
	return SZ_128K;
}

phys_addr_t board_get_usable_ram_top(phys_size_t total_size)
{
	/* Keep generic bootloader DMA allocations below the 32-bit boundary. */
	return min_t(phys_addr_t, gd->ram_top, 0x100000000ULL);
}

int arch_setup_dest_addr(void)
{
	/* Relocation ceiling is not the top of usable DMA/download memory. */
	gd->relocaddr = min_t(phys_addr_t, gd->relocaddr, MT6763_UBOOT_TOP);
	return 0;
}

void reset_cpu(void)
{
	psci_system_reset();
}

int print_cpuinfo(void)
{
	printf("CPU:   MediaTek MT6763 (stock LK chainload)\n");
	return 0;
}
