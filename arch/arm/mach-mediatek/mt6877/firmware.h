/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef MT6877_FIRMWARE_H
#define MT6877_FIRMWARE_H

#include <linux/types.h>

#define MT6877_FDT_MAX_SIZE 0x100000
#define MT6877_MAX_BANKS 8

extern unsigned long mt6877_firmware_fdt;
int mt6877_lk_import(void *control, const void *firmware, u64 address);
int mt6877_lk_reserve(void *control, const void *firmware, u64 address);

#endif
