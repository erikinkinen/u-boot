.. SPDX-License-Identifier: GPL-2.0+

Volla Phone X (Yggdrasil X)
===========================

This initial MT6763 target is entered as an Android kernel payload by the
unlocked Android 10 LK. It is not a replacement for preloader, LK, or secure
firmware. LK must initialize DRAM and the USB clocks/supply before entry.

Build with ``mt6763_yggdrasilx_defconfig``. LTO is disabled. The initial
configuration must enable the clock framework: the T-PHY driver obtains its
26-MHz reference through the fixed-clock provider. With CONFIG_CLK disabled,
the optional clock lookup returns ENOSYS and prevents USB PHY probing.
The clock-enabled build has been verified to enumerate U-Boot fastboot and
execute OEM commands on Android 10 firmware with the stock recovery DTB/DTBO.

The shared MT6763 environment searches every eMMC partition for
``/extlinux/extlinux.conf`` and ``/boot/extlinux/extlinux.conf``, then enters
USB fastboot on failure, with a 64-MiB download buffer at
0x58000000. The control DTB describes the four GiB reported by live Android
10 LK and reserves every fixed firmware region in that handoff. The three
adjacent ram_console/pstore/minirdump blocks are represented by one reservation.
Unallocated dynamic OS reservations are not firmware allocations at this stage.
Relocation remains below 0x44000000; the download window does not overlap its
stack/malloc reservation. Kernel, OS DTB and initramfs may be placed at
0x48000000, 0x52000000 and 0x55000000 respectively, subject to size limits and
hardware qualification. The layout description alone does not qualify all RAM.

The Android 10 stock handoff reports different framebuffer, modem and ATF-log
reservations from Yggdrasil's Android 9 firmware. Do not substitute the A9
board's reservation map or firmware SMC IDs. The fixed reservation map and
Linux NCM debug-initramfs handoff have been tested on the Android 10 board.

MMC support uses the shared MT6763 clock and MSDC drivers. LK's
enabled PMIC rails and strap-selected Aux2 pinmux are preserved. The target
has been tested at 13 MHz on the eight-bit bus: GPT discovery and a complete
32-MiB boot-partition read matched the installed image's host CRC32. Standard
MMC writes are enabled, but physical writes have not been qualified by these
read tests. The default boot path only reads storage. Distributions provide
the extlinux
configuration and choose kernel, DTB, initramfs and command-line paths.
No partition name, OS path or distribution-specific arguments are compiled
into U-Boot. The
standard sysboot loader passes the raw initramfs size to the OS boot command.
No persistent environment or firmware partition is modified when boot files
are absent. Keep configuration and image files trusted: sysboot replaces
the previous board-specific file-size checks with the standard loader.

The board explicitly enables ``CONFIG_MT6763_LK_HANDOFF``. This shared SoC
firmware-handoff path quiesces inherited scanout and stops both watchdogs before
OS handoff. Linux has successfully booted through this A10 path.
No native U-Boot display driver or speculative firmware calls are enabled.

LK packaging must preserve the Android 10 boot-header-v2 layout and stock DTB
and DTBO expectations; the U-Boot control DTB is not LK's input DTB. Firmware
partition flashing is a separate explicit operation, not a build side effect.

When creating the compressed kernel payload, zero-pad the binary to cover at
least the little-endian ``image_size`` field at offset 0x10 in its ARM64 Image
header. This includes the initial stack/BSS footprint and can exceed the file
size. Round that up to a MiB and use stored gzip blocks to keep the compressed
payload longer than LK's 512-KiB appended-DTB search window. Append LK's stock
DTB after that gzip stream, not U-Boot's internal control DTB.

The official A10 UBports bootstrap contains a standalone DTBO from a different
build than its recovery image. The recovery image's embedded DTB and embedded
recovery-DTBO table form the paired inputs used for this bring-up; do not assume
the separately supplied DTBO has identical phandles. Validate overlay application
and table bounds before constructing the boot/DTBO images.

Android 10 LK also rejects input reservations overlapping its own firmware
mblocks. A stale Linux DTB containing ramoops at 0x54410000 (size0xd0000)
triggered ``reserved_memory_conflict_check`` against LK's pstore mblock
(size0xe0000), followed by an infinite loop and watchdog reset before OS
handoff. Supply LK with the unmodified stock recovery DTB and its paired
embedded DTBO, rather than editing a Linux DTB to satisfy LK. U-Boot's control
DTB and the final Linux DTB are separate inputs; their reservations must not
be removed to accommodate LK's input checks.
