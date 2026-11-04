.. SPDX-License-Identifier: GPL-2.0+

Volla Phone X23 (Vidofnir)
=========================

This target is entered as an ARM64 Linux Image by MediaTek's Android LK
bootloader. LK must initialize DRAM, controller clocks and power supplies,
and pass the updated device tree in x0. Do not install U-Boot in an LK or
preloader partition.

Build with::

    make mt6789_vidofnir_defconfig
    make CROSS_COMPILE=aarch64-linux-gnu-

Package the resulting Image in the firmware's Android boot wrapper. Keep
the matching stock vendor_boot DTB and DTBO available to LK; U-Boot uses its
own control tree for device drivers. Distribution packaging owns the image
wrapper, verification metadata and operating-system boot configuration.

The target preserves x0 before ARM64 initialization and imports memory banks,
fixed reserved-memory ranges and the firmware reservation table into its
control tree. It also reserves the original FDT for subsequent inspection.
No fixed DRAM capacity or panel identity is inferred from the unpatched
vendor_boot DTB. Relocation stays below 0x44000000 and generic allocations
below the 32-bit DMA boundary. The MMU's DDR extent follows the imported
memory banks.

The initial console is recorded in RAM and accessible through the polled
MUSB fastboot gadget using ``fastboot oem console``. The USB2 port uses the
T-PHY v2 layout at 0x11f40000 and a 26 MHz reference clock. Firmware must
leave the USB controller clocked and powered. Host mode and cold hardware
initialization are not implemented.

The UFS host supports the firmware-initialized Micron storage device using
the MT6789 clock tree and infracfg host resets. After UFS initialization, the
environment enumerates SCSI devices and every partition returned by ``part
list``, searching both ``/extlinux/extlinux.conf`` and
``/boot/extlinux/extlinux.conf``. It does not require a bootable partition flag.
USB fastboot is the fallback if no extlinux configuration boots successfully.
The distribution owns partition selection, filesystem layout,
kernel arguments and extlinux configuration; no OS name or userdata partition
number is embedded in the board environment. Booting does not write storage.

The board explicitly enables ``CONFIG_MT6789_LK_HANDOFF`` to select the shared
SoC firmware-handoff path; selecting MT6789 alone does not enable it.
Before operating-system handoff, both inherited overlay engines are disabled
and the active RDMA engine is stopped and reset, with bounded idle checks.
The display register interface must remain powered and clocked by firmware.
The watchdog is also stopped; any shutdown failure prevents handoff. The
firmware reservation table and fixed reserved-memory ranges are copied to
the independent OS FDT so the OS does not allocate firmware-owned RAM.
There is no persistent environment or automatic media write.
