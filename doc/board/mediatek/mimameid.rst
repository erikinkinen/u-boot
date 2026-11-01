.. SPDX-License-Identifier: GPL-2.0+

Volla Phone 22 (Mimameid)
=========================

This target chainloads U-Boot as an ARM64 Linux Image from the existing
Android 12 LK bootloader. LK must initialize DRAM, clocks and power supplies.
Do not install this image in a preloader or LK partition.

Build with::

    make mt6768_mimameid_defconfig
    make CROSS_COMPILE=aarch64-linux-gnu-

Use an Android boot image wrapper with the firmware's stock DTB and matching
DTBO. The DTB built into U-Boot is independent of the DTB supplied to LK.
An unlocked bootloader is required. Preserve a known-good boot slot and its
firmware before testing an alternate slot.

The target provides the polled MUSB fastboot gadget, memory loading and
``booti``. It describes four GiB of DRAM and preserves the fixed firmware
reservations. Relocation is limited to addresses below 0x44000000, while DMA
allocations remain below four GiB. The separate 64 MiB download buffer starts
at 0x58000000. Kernel, FDT and initramfs load addresses do not overlap it or
the firmware reservations.

The eMMC controller uses PIO transfers at up to 13 MHz. The
board selects the crystal clock paths and preserves LK's pin and regulator
setup. Standard MMC writes are enabled, but physical write validation is
separate from the tested read and filesystem-boot paths. Enabling writes does
not itself issue a media write; the default boot path only reads storage. The
``sysboot`` command is available for distribution-provided extlinux files.
The default environment searches all eMMC partitions for
``/extlinux/extlinux.conf`` and ``/boot/extlinux/extlinux.conf``, falling back
to USB fastboot when no configuration boots successfully. Kernel filenames,
root partition selection and command-line policy belong in those files,
not in the board environment. Updating the LK-facing U-Boot wrapper is a
separate operation from loading an operating system.

OS handoff
----------

LK's display engines can still be fetching the inherited framebuffer when
U-Boot starts. Before entering the OS, ``board_preboot_os()`` stops the
registered watchdogs, disables both overlay engines and stops/resets active
RDMA. Each hardware wait is bounded. A watchdog or scanout stop failure
prevents handoff rather than allowing the OS to replace display IOMMU
mappings while inherited DMA is active.

The board explicitly enables ``CONFIG_MT6768_LK_HANDOFF`` to select this
shared SoC firmware-handoff path. Selecting MT6768 alone does not enable it.
This hook is the sole owner of inherited scanout shutdown on this target;
there is no native U-Boot display driver. It requires LK to leave the display
register interface powered and clocked until OS handoff. It does not set up
the panel, reset the PMIC link or initialize a cold display power domain.
If native display support is added, transfer shutdown ownership to that
driver rather than retaining two independent owners of the same registers.
Different LK firmware or memory layouts require a separate handoff audit.

There is no native display support. Console output is recorded in memory
and can be retrieved with
``fastboot oem console``. There is no dependency on a particular Linux
distribution, root filesystem layout or kernel command line.
