.. SPDX-License-Identifier: GPL-2.0+

Volla Tablet (Mimir)
===================

Mimir uses the MT8781 variant of the MT6789 platform. Build its LK-chainloaded
configuration with::

    make mt6789_mimir_defconfig
    make CROSS_COMPILE=aarch64-linux-gnu-

The configuration uses the MT6789 firmware handoff backend documented in
:doc:`vidofnir`. LK must initialize DRAM, UFS supplies and controllers, USB,
and the display, and pass its updated device tree in x0. Memory banks and
firmware reservations are imported from that tree; no tablet RAM capacity
or framebuffer address is built into U-Boot. The backend stops the inherited
display engines before transferring control to the operating system.

The peripheral addresses and USB PHY tuning follow the M100TBR200/tb8781p1_64
board selected by the downstream mimir.config. This identifies the shared
controller layout; it does not establish that a particular shipping firmware
has the required handoff behavior.

The default environment scans UFS partitions for extlinux.conf and falls back
to USB fastboot. It does not save environment changes automatically. Cold
controller initialization, USB host mode and tablet display initialization
are unsupported.

Hardware validation is deferred. Before booting, verify the stock firmware's
memory and reservation handoff, UFS enumeration, USB recovery, and display DMA
shutdown. Use a recoverable Android boot-image wrapper with metadata from the
actual tablet's stock image, retaining its vendor_boot and DTBO. Do not reuse
the Phone X23 wrapper's Android version or security patch metadata. This target
must not replace the preloader or LK.
