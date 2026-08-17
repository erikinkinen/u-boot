.. SPDX-License-Identifier: GPL-2.0+

Volla Phone Plinius (Ansuz)
===========================

The Volla Phone Plinius uses the MediaTek MT6878. The stock Little Kernel
(LK) bootloader can load U-Boot as the kernel payload of an Android boot
image. Keep the firmware that initializes DRAM, clocks and power domains.

Build
-----

.. code-block:: bash

   make CROSS_COMPILE=aarch64-linux-gnu- mt6878_ansuz_defconfig
   make CROSS_COMPILE=aarch64-linux-gnu-

U-Boot is position independent and linked at 0x50700000. For the stock LK
boot path, package the gzip-compressed ``u-boot.bin`` in a version 4 Android
boot image. Keep the board's matching vendor boot and DTBO images.

Memory and inherited peripherals
--------------------------------

The control tree describes eight GiB of RAM. U-Boot confines relocation,
stack and allocation arenas below 0x62700000 within the BL33 reservation.
Other firmware allocations are not fully represented in the control tree,
so the remainder of DRAM must not be treated as a generic download arena.

USB2 uses MTU3 with the T-PHY v2 port at 0x11f40000. The UFS host is at
0x112b0000. These controllers depend on firmware-initialized clocks and
power; fixed-clock inputs are placeholders rather than native gate ownership.
The borrowed UFS PHY compatible also requires a native hardware audit.
Splitting the SoC DTSI from the board DTS does not resolve those limitations.

Recovery and OS handoff
-----------------------

U-Boot scans SCSI devices 0 through 3 on UFS for the GPT partition named
``userdata``. It loads ``/boot/extlinux/extlinux.conf`` from that partition
and uses the distribution's kernel, initramfs and device tree. The load
addresses lie below the BL33 reservation at 0x50700000.

If no entry boots, U-Boot starts USB fastboot with the download buffer at
0x56000000. Use ``fastboot oem console`` to read the recorded console. To
boot a kernel, raw initramfs and device tree staged at ``kernel_addr_r``,
``ramdisk_addr_r`` and ``fdt_addr_r``, set ``ramdisk_size`` to the initramfs
size in hexadecimal bytes and use ``run boot_mainline``.

Before entering the OS, U-Boot stops the registered watchdogs and the
OVL0_2L display engine left active by LK. If the overlay stays busy,
U-Boot resets it and waits once more. A watchdog or overlay shutdown
failure halts the handoff. The last image may remain visible on the
command-mode panel after DMA stops.

For direct BL33 entry through bl2_ext, disable
``CONFIG_MT6878_LK_DISPLAY_HANDOFF``. Only the LK path guarantees access
to the powered display registers.
