// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2026 Erik Inkinen
 */

#include <asm/global_data.h>
#include <asm/system.h>
#include <fdtdec.h>
#include <linux/kernel.h>
#include <linux/sizes.h>

DECLARE_GLOBAL_DATA_PTR;

/* bl2_ext reserves this entire range for BL33. */
#define MT6878_BL33_END	0x62700000

int dram_init(void)
{
	return fdtdec_setup_mem_size_base();
}

u64 get_page_table_size(void)
{
	/*
	 * The generic estimator reserves 64 KiB for the two MT6878 page-table
	 * sets and later block splitting.  The 8 GiB mobile memory map exhausts
	 * that reservation while creating the second set, before any console is
	 * available.  Leave enough headroom for both complete sets and the
	 * emergency split tables.
	 */
	return SZ_128K;
}

phys_addr_t board_get_usable_ram_top(phys_size_t total_size)
{
	/*
	 * Keep U-Boot's relocation, stack and malloc arena in the dedicated
	 * 0x50700000..0x626fffff BL33 reservation. The rest of DRAM contains
	 * secure-world, modem, framebuffer and other firmware allocations which
	 * are not completely represented by the early U-Boot control FDT yet.
	 */
	return min_t(phys_addr_t, gd->ram_top, MT6878_BL33_END);
}

void reset_cpu(void)
{
	psci_system_reset();
}

int print_cpuinfo(void)
{
	printf("CPU:   MediaTek MT6878\n");
	return 0;
}
