/* SPDX-License-Identifier: GPL-2.0+ */
#include <linux/linkage.h>

.pushsection .data
.balign 8
.global mt6877_firmware_fdt
mt6877_firmware_fdt:
	.quad 0
.popsection

ENTRY(save_boot_params)
	adrp x1, mt6877_firmware_fdt
	add x1, x1, :lo12:mt6877_firmware_fdt
	str x0, [x1]
	b save_boot_params_ret
ENDPROC(save_boot_params)
