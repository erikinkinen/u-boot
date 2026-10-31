.. SPDX-License-Identifier: GPL-2.0+

Volla Phone Quintus (Algiz)
==========================

Algiz uses MT6877 and enters U-Boot through the stock Android 13 LK kernel
handoff. LK must initialize DRAM, clocks, power supplies and USB before entry.
This is not a standalone cold-boot replacement for the vendor firmware.

Build
-----

.. code-block:: bash

   make CROSS_COMPILE=aarch64-linux-gnu- mt6877_algiz_defconfig
   make CROSS_COMPILE=aarch64-linux-gnu-

The position-independent payload uses the ARM64 Linux Image header at
0x40080000. Android image wrapping and installation depend on the retained
firmware version and are separate from the U-Boot binary build. Preserve
the stock firmware device trees and recovery path when preparing a wrapper.

Memory and USB
--------------

LK must pass its updated FDT in x0 using the ARM64 Linux Image entry
contract. U-Boot validates and imports up to eight runtime RAM banks,
the reservation table and every fixed reserved-memory reg tuple. It keeps
the source FDT reserved and copies the fixed reservations into the final
OS tree. Source data remains unchanged. Size-only dynamic pools have no
fixed allocation to import; nonempty reservation address translations are
unsupported and rejected.

There is no static RAM capacity in the board control tree. An unmodified
stock base FDT still describes only its low bank; this code does not infer
the production capacity from the device name. Missing, malformed or
overlapping memory banks prevent startup. Firmware must provide a contiguous
usable 0x40000000..0x43ffffff entry/relocation arena, without a fixed firmware
reservation or source FDT overlapping that area.

U-Boot relocation stays below 0x44000000, even when LK describes additional
banks. The LMB map for OS loading spans 0x40000000..0x6fffffff and excludes
the U-Boot stack and fixed firmware reservations. Load the kernel at
0x50000000, the initramfs at 0x56000000 and the DTB at 0x58000000. This
leaves 96 MiB for the kernel and 32 MiB for the initramfs. The fastboot
download buffer is at 0x60000000. Cache mappings
and the OS memory description cover the reported banks. Storage DMA,
firmware ownership and display shutdown remain separate qualification
requirements. The larger early heap and stack allowance support a firmware
tree up to one MiB.

The USB2 peripheral uses MTU3 and a T-PHY v2 port at 0x11e40000. Firmware must
leave the controller powered and clocked. The fixed-clock inputs currently
stand in for firmware-owned controller clocks; native gate ownership remains
an integration requirement. PHY tuning and peripheral mode are board data.

Recovery and OS handoff
-----------------------

The default environment probes UFS and finds the GPT ``userdata`` partition.
It loads ``/boot/extlinux/extlinux.conf`` from that partition and falls back
to USB fastboot if storage or boot configuration is unavailable. The fastboot
download buffer is at 0x60000000. Console output is recorded in memory and
can be retrieved using ``fastboot oem console``. Raw initramfs payloads are
supported for ARM64 Linux boot. Kernel paths, arguments and userspace policy
belong to the distribution. UFS currently relies on LK retaining its clocks
and supplies until native MT6877 clock and PMIC control is available.

EFI loading and standard boot discovery are disabled. EFI memory reservation
did not complete with the retained firmware setup; that path is unsupported,
not established as a fixed generic EFI defect.

The selected ``CONFIG_MT6877_LK_HANDOFF`` path stops registered watchdogs
at the board preboot hook and refuses OS entry if shutdown fails. This is
firmware-handoff code, not a board initialization side effect. Target hardware
regression is required before replacing an accepted installed payload.
There is still no native display driver or inherited display-DMA shutdown
contract; those require an MT6877-specific audit and hardware validation.
