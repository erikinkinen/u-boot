// SPDX-License-Identifier: GPL-2.0+
#include <hang.h>
#include <init.h>
#include <wdt.h>

void board_preboot_os(void)
{
	int ret = wdt_stop_all();

	if (ret) {
		printf("Watchdog stop failed (%d); refusing OS handoff\n", ret);
		hang();
	}
}
