.. SPDX-License-Identifier: GPL-2.0+

Volla Phone (Yggdrasil)
=======================

This target supports the MT6763-based Volla Phone as a second-stage payload
after the stock Android 9 LK bootloader. It is not an SPL, preloader or LK
replacement. The Volla Phone X is a different board and is not covered by this
target, even though it uses the same SoC family.

Product identity
----------------

The Volla Phone, codename Yggdrasil, uses the Gigaset GS290 platform. The
manufacturer's `Volla Phone manual`_ identifies Gigaset GS290 as its radio
equipment type. Retain the Volla target name to identify the firmware handoff
described here; the platform relationship does not establish that a GS290
running different stock firmware satisfies that entry contract. In particular,
do not substitute GS290 boot images or assume identical panel revisions from
the product name alone.

.. _Volla Phone manual: https://volla.online/de/resources/Manuals/02.User-Manual_DE.pdf

Firmware handoff
----------------

The supported chain is Boot ROM, vendor preloader/secure firmware, LK, then
U-Boot. Firmware must initialize DRAM, the PMIC supplies, eMMC pin multiplexing
and the USB clock/supply path before entering U-Boot. U-Boot does not retrain
DRAM or reset the live PMIC serial link. Only the verified four-GiB board memory
layout is described; the reservations in the board DT must remain protected.
Different firmware or memory layouts require a new handoff audit.

LK enters the position-independent ARM64 payload at 0x40080000. U-Boot relocates
below 0x44000000, leaving the Linux loading area and firmware logs untouched.
The stock DTB/DTBO used by LK is separate from the DTB subsequently supplied to
Linux. Do not replace an authenticated stock DTBO merely to change Linux's DT.

The Android boot-image wrapper is firmware-specific. On this Android 9 LK,
the compressed payload must be large enough for LK's 512-KiB DTB-tail search;
an ordinarily compressed small U-Boot image can underflow that search. The
tested wrapper uses a stored gzip stream containing a zero-padded one-MiB
payload followed by the stock DTB. Boot-image packaging and AVB policy belong
to the image-building tools, not to the U-Boot binary.

Build
-----

The validated build uses Clang with AArch64 GNU binutils (including BFD ld)::

    make mt6763_yggdrasil_defconfig
    make CROSS_COMPILE=aarch64-linux-gnu- \
        CC='clang --target=aarch64-linux-gnu' LD=aarch64-linux-gnu-ld.bfd

The output is ``u-boot.bin``. Keep a recoverable copy of the existing Android
boot partition and a working preloader/fastboot recovery path before replacing
its boot-image wrapper. The MediaTek LK ``fastboot boot`` command is not a
supported RAM-boot route for this board.

Linux handoff
-------------

U-Boot owns the final transition away from LK's inherited scanout and watchdog
state. Before entering Linux it stops registered watchdogs and clears only the
SPM PCM watchdog-enable bit using its keyed write, with readback verification.
It stops active overlay engines and resets active RDMA using bounded hardware
state checks. A failed stop prevents handoff rather than allowing Linux to
replace display IOMMU mappings under active DMA. This does not provide a native
U-Boot display driver; serial console recording and USB fastboot are available.

This target deliberately retains LK's display programming until OS handoff.
There is no U-Boot video or SPM driver competing for these engines. The board's
``board_preboot_os()`` hook is the sole handoff owner; it runs before the ARM64
Linux cache/MMU cleanup. Its accesses are limited to the MT6763 overlay/RDMA
engines and the PCM watchdog-enable field, not arbitrary display reprogramming
or PMIC initialization. This hook lives in the MT6763 LK-handoff code and is
enabled explicitly by ``CONFIG_MT6763_LK_HANDOFF`` in the board configuration;
it is not enabled merely by selecting MT6763. Other boards must verify the
firmware initialization contract before enabling it. The normal TOPRGU
watchdog remains owned by the watchdog
driver, whose stop operation verifies its enable-bit readback. If native video
or SPM support is added, transfer this cleanup to those drivers rather than
leaving two owners of the same registers.

The inherited initialization requirements above are the supported second-stage
entry contract, not evidence of standalone boot support. In particular, do not
try to cold-reset a live PMIC link or retrain DRAM merely to remove a firmware
dependency. A standalone target would need separately implemented and qualified
initialization, and is outside this chainload target's contract.

The shared MT6763 environment enumerates every eMMC partition and searches
``/extlinux/extlinux.conf`` and ``/boot/extlinux/extlinux.conf``. It uses the
standard sysboot loader, then enters USB fastboot if no configuration boots.
Partition enumeration includes partitions beyond 30 and does not require a
GPT bootable flag, so existing Android layouts need no GPT modification.
The distribution owns all kernel, DTB, initramfs paths and arguments.
No userdata name, Linux file paths or distribution-specific arguments are
compiled into U-Boot.
The standard loader replaces the previous board-specific file-size checks;
keep boot configuration and image files trusted. The MMC configuration enables
standard writes at 13 MHz, but the tested read and filesystem-boot paths do not
qualify physical writes or high-speed operation. The default boot commands
only read storage; write availability does not initiate a media write.

The fastboot OEM command execution option is a development interface on an
unlocked device, not an authenticated production update mechanism. Normal boots
do not require host-side RAM downloads once the storage payload is installed.
