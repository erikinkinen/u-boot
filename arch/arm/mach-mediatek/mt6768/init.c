// SPDX-License-Identifier: GPL-2.0+
#include <asm/global_data.h>
#include <asm/system.h>
#include <fdtdec.h>
#include <linux/kernel.h>
#include <linux/sizes.h>

DECLARE_GLOBAL_DATA_PTR;

/* Keep relocation below LK's initramfs, DTB and firmware reservations. */
#define MT6768_UBOOT_TOP 0x44000000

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
	/* DMA allocations must stay below four GiB, not below relocation. */
	return min_t(phys_addr_t, gd->ram_top, 0x100000000ULL);
}

int arch_setup_dest_addr(void)
{
	gd->relocaddr = min_t(phys_addr_t, gd->relocaddr, MT6768_UBOOT_TOP);
	return 0;
}

void reset_cpu(void)
{
	psci_system_reset();
}

int print_cpuinfo(void)
{
	printf("CPU:   MediaTek MT6768 (stock LK chainload)\n");
	return 0;
}
