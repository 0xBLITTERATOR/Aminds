SOURCES - every source this record consulted, with its URL, version or
commit, licence, PROPOSED grade (the ruling is Francesco's, domande.md Q3)
and what it is cited for. Local copies are outside the repository; nothing
below is committed except this list and the short extracts in
ev_spec_extracts.md.

Grades: PRIMARY (ground truth for the host-platform question named);
VENDOR (secondary, official board facts, ADR-0060 S4's class); HYP
(hypothesis-grade implementation source: read and cited at the pin, never
copied, every fact confirmed on the board before it is built on); NOT
ADMITTED (pointer only).
Retrieval: 2026-11-21. Clones read-only under /home/francesco/aminds-build/;
downloads in /home/francesco/aminds-build/ref-notes-usb/web/.

----------------------------------------------------------------------
A. SPECIFICATIONS AND DATASHEETS
----------------------------------------------------------------------

S-XHCI  eXtensible Host Controller Interface for USB (xHCI) Requirements
        Specification, Intel document 868295, Revision 1.2c, October 2025.
        URL: https://cdrdv2.intel.com/v1/dl/getContent/868295 (listed at
        https://www.intel.com/content/www/us/en/products/docs/io/universal-
        serial-bus/universal-serial-bus-specifications.html, which also lists
        Rev 2.0 as 868296). Public, no registration.
        Licence/terms: "(C) 2008-2025 Intel Corporation. All rights
        reserved"; "NO LICENSE ... TO ANY INTELLECTUAL PROPERTY RIGHTS IS
        GRANTED BY THIS DOCUMENT" (p.2). Intel's page mentions an adopters
        agreement whose scope was not read (findings F2.2).
        Local: web/specs/868295, sha256 0b06318005c3e0c8b896f2a002c2a3c7
        8426b5fdacac4ad1cc02ffec15835190; 600 pages, text layer on all.
        PROPOSED grade: PRIMARY for the xHC programming model. Limit: the
        VL805 is a 1.0 controller (HCIVERSION 0x100, per Circle); 1.1/1.2
        features only behind their capability bits; Rev 1.0 not located.
        Cited for: polling without interrupts (p.69), IHI and port mapping
        (p.329), the 64 KB rule (p.403), the subset of findings F1.6.

S-USB2  Universal Serial Bus Specification Revision 2.0, usb.org package
        usb_20_20250603.zip (2025-06-03).
        URL: https://www.usb.org/sites/default/files/usb_20_20250603.zip.
        Public. Terms: usb.org "AS IS" disclaimer (agent note); not read.
        PROPOSED grade: PRIMARY for the bus protocol: chapter 9 (requests,
        descriptors), chapter 11 (hubs, the transaction translator).
        Status: LOCATED, NOT READ (owed before the first release's Gate 2,
        findings F1.7, F7 A-ii).

S-HID   Device Class Definition for Human Interface Devices (HID), Firmware
        Specification, Version 1.11 (6/27/01).
        URL: https://www.usb.org/sites/default/files/hid1_11.pdf. Public.
        Terms: "(C)1996-2001 USB Implementers' Forum - All rights reserved"
        (p.1).
        Local: web/specs/hid1_11.pdf, sha256 206272dacaf01ff34beda038b8ed59ab
        bb02f028394896345c393bc026795d36; 97 pages.
        PROPOSED grade: PRIMARY for the HID class: boot protocol (Appendix
        B), boot keyboard requirements (Appendix F.3), the class requests.
        Note: the repository has never held it; the RP2040 firmware cites
        TinyUSB's headers for the HID layouts instead
        (firmware/rp2040/include/am_mouse_report.h:12-16).

S-HUT   HID Usage Tables, Version 1.7 (2026-01-27).
        URL: https://usb.org/sites/default/files/hut1_7.pdf. Public.
        Local: web/specs/hut1_7.pdf, sha256 65e85bd8cb146a7ee5c905bf5ab0a12a
        6d6925d1c866bad609a772fbdfeb8df5; 441 pages.
        PROPOSED grade: PRIMARY for usage codes (keyboard page 0x07, generic
        desktop page for the pads). Status: located; not re-read here.

S-BCM   BCM2711 ARM Peripherals, release 4 (2022-01-18), Raspberry Pi Ltd.
        URL: https://datasheets.raspberrypi.com/bcm2711/bcm2711-
        peripherals.pdf. Public; "All rights reserved".
        Local: web/specs/bcm2711-peripherals.pdf, sha256 d6e16ea089a1716e
        80621f99a26e130a2379f0a81d945dc22e4f80dc49dcdc78.
        Grade: PRIMARY already (Manifest v2.2 4.3.1, lines 712-713).
        Cited for: the PCIe address range (p.4-5), DMA channel 11 (p.64),
        the ETH_PCIe interrupt table and its routing (p.88-89). Silent on
        the PCIe controller's registers (findings F1.1).

S-PCISIG PCI Express Base Specification, PCI Express CEM Specification,
        PCI Local Bus / PCI-to-PCI Bridge (configuration header layout).
        Not obtained. Not located publicly in this research; believed to be
        distributed by PCI-SIG to members (to be verified, not assumed).
        Consequence: the configuration-header layout and the 100 ms rule
        after PERST# reach this record only through Linux's citation
        (pcie-brcmstb.c:1285-1286, "PCIe CEM specification sections 2.2,
        PCIe r5.0, 6.6.1") [HYP].

S-VL805 VIA Labs VL805 product page, https://www.via-labs.com/
        product_show.php?id=48: 4 ports, xHCI 1.0, PCIe 2.0 x1 (agent note).
        No public datasheet. An unofficial copy on a third-party forum:
        NOT ADMITTED (unknown provenance).

----------------------------------------------------------------------
B. VENDOR DOCUMENTATION AND TOOLS (Raspberry Pi Ltd)
----------------------------------------------------------------------

S-RPDOC raspberrypi/documentation, commit 97485d9742bcd15765f208d8c01735d74d542650
        (https://github.com/raspberrypi/documentation).
        Licence: CC BY-SA 4.0 (its LICENSE.md).
        Files: documentation/asciidoc/computers/raspberry-pi/
          usb-bus-on-raspberry-pi.adoc (sha256 b5ee38f0c0ea1c80896ff4bff0518d007694812f966cf0506c2ac9606d082721):34, the
            USB 2.0 hub inside the VL805;
          boot-eeprom.adoc (sha256 57039700ff6803f9977bdd206ba2814b62618910730aa9a1fa4550b02ec6ad08):315-316, vl805.bin for rev
            1.3 and earlier only;
          eeprom-bootloader.adoc, bootflow-eeprom.adoc, pcie.adoc,
          revision-codes.adoc (no 1 GB rev 1.5 row).
        PROPOSED grade: VENDOR (ADR-0060 S4's class, extended beyond EMMC2).

S-RPEEP raspberrypi/rpi-eeprom, commit 439fc2e934737cb6b718b837ec0870ac85bf7409.
        Licence: BSD-3-Clause.
        rpi-eeprom-update (sha256 3736b96ca5a6696a62edd8bcbc8c93213c0daffa21f35efde3a670f0c57736f7):743-747 (the dedicated
        VL805 EEPROM rule); the release notes (VL805 firmware 0x138C0, split
        transactions, 2023-01-04).
        PROPOSED grade: VENDOR.

S-MBOX  Raspberry Pi firmware wiki, "Mailbox property interface",
        https://github.com/raspberrypi/firmware/wiki/Mailbox-property-interface
        (last edited 2023-12-07). Does NOT list NOTIFY_XHCI_RESET.
        Grade: VENDOR; cited for its silence and what it does list.

----------------------------------------------------------------------
C. IMPLEMENTATION SOURCES (read, never copied)
----------------------------------------------------------------------

S-CIRCLE Circle, https://github.com/rsta2/circle.
        Pinned: tag Step51.1.1 (annotated) -> commit
        7a81e1b480fe7d19fc1fc695b89bff0a0848f44b (2026-09-25). master at
        retrieval: 20bc3101116de089a9a6deb6d5d909725cbf26be
        (Step51.1.1-1-g20bc3101; the one later commit touches .github only).
        Licence: GPL-3.0-or-later (LICENSE; file headers). Its PCIe bridge
        is "ported from the Linux driver", Broadcom, GPL-2.0+
        (lib/bcmpciehostbridge.cpp:4-7); some gamepad drivers carry GPLv2
        origins (USB_Host_Shield_2.0; Pekka Poyry); usbgamepad*.cpp ported
        from USPi.
        Clone: /home/francesco/aminds-build/ref-circle (read-only).
        Files read: lib/bcmpciehostbridge.cpp, include/circle/
        bcmpciehostbridge.h, include/circle/bcm2711.h, bcm2711int.h,
        memorymap64.h, sysconfig.h, bcmpropertytags.h; lib/memory64.cpp,
        translationtable64.cpp, machineinfo.cpp; lib/usb/xhci*.cpp,
        include/circle/usb/xhci*.h, xhciconfig.h; lib/usb/usbdevice.cpp,
        usbdevicefactory.cpp, usbstandardhub.cpp, usbhiddevice.cpp,
        usbkeyboard.cpp, usbmouse.cpp, usbgamepad*.cpp; lib/usb/README;
        doc/issues.txt, usb-plug-and-play.txt, dma-buffer-requirements.txt,
        memorymap.txt, cmdline.txt; README.md; CHANGELOG.md.
        Size (wc -l): PCIe bridge 1,481 (about 700 on the Pi 4 path); xHCI
        4,394; USB core 3,501; hub 821; HID keyboard and mouse 1,247;
        gamepads 3,383.
        PROPOSED grade: HYP (his "b", 2026-11-21). On PCIe it is not
        independent of Linux (findings F2.4).
        Cited for: the sequence summaries of findings F1.2-F1.7, every one
        at file:line; the VL805's Supported Protocol reading (xhciconfig.h:
        74-79); the notify (xhcidevice.cpp:144-150); the internal xHCI
        (sysconfig.h:178-189). Spot-checked by the session: xhciconfig.h,
        bcmpropertytags.h:48, xhcidevice.cpp:140-158, memorymap64.h:75-77,
        sysconfig.h:176-190.

S-LINUX Linux mainline, https://git.kernel.org/pub/scm/linux/kernel/git/
        torvalds/linux.git. Pinned: v6.12, commit
        adc218676eef25575469234709c2d87185ca223a (tag object 06090c9b).
        Licence: GPL-2.0; pcie-brcmstb.c GPL-2.0+.
        Local: /home/francesco/aminds-build/ref-linux/ (sparse; each file
        verified by blob hash against the pinned tree; agent note).
        Files: drivers/pci/controller/pcie-brcmstb.c, drivers/firmware/
        raspberrypi.c, include/soc/bcm2835/raspberrypi-firmware.h,
        drivers/reset/reset-raspberrypi.c, drivers/usb/host/pci-quirks.c,
        xhci-pci.c, xhci.h, xhci-ring.c, arch/arm/boot/dts/broadcom/
        bcm2711.dtsi, bcm2711-rpi.dtsi, bcm2711-rpi-4-b.dts.
        PROPOSED grade: HYP, for the BCM2711 PCIe root complex, the tag and
        its payload, the DT windows (ADR-0073 S5: Linux "needs asking").
        Spot-checked by the session: bcm2711.dtsi:550-590;
        pcie-brcmstb.c:708-720, :1040-1052, :1268-1302.

S-LINRPI Raspberry Pi downstream Linux, https://github.com/raspberrypi/linux,
        branch rpi-6.12.y at commit dcc3a57b713fe33c33a9eba7e0704bc87aed6698.
        Licence: GPL-2.0. Local: /home/francesco/aminds-build/ref-linux-rpi/
        (plain files, blob hashes checked; agent note).
        PROPOSED grade: HYP, for the VL805 quirks (drivers/usb/host/
        xhci-pci.c:464-473).

S-UBOOT U-Boot, https://github.com/u-boot/u-boot. Pinned: v2026.10, commit
        5508406582f6f7120dce0c4b3059819a41788db2 (tag object a58e2b7a).
        Licence: GPL-2.0 (pcie_brcmstb.c, reset-raspberrypi.c), GPL-2.0+
        (msg.c, mbox.h, xhci-ring.c).
        Local: /home/francesco/aminds-build/ref-uboot/ (sparse, shallow).
        PROPOSED grade: HYP, as Linux. Cited for: the notify
        (arch/arm/mach-bcm283x/msg.c:213-249), its tag (mach/mbox.h:511), the
        firmware dma-ranges copy (board/raspberrypi/rpi/rpi.c:617-621).
        The 2020 Enable-Slot fix, commit 61293f519ef75b3ead00a083f65811df31692b9d
        (2020-05-25), is cited from the web; it is not in the shallow clone.

----------------------------------------------------------------------
D. SECONDARY POINTERS (not admitted as evidence)
----------------------------------------------------------------------

S-UBML  U-Boot mailing list, "XHCI bringup on the Raspberry Pi 4",
        https://lists.denx.de/pipermail/u-boot/2020-April/405216.html
        (unreachable from here; only a search summary was seen). Related:
        2023-July/525684.html, 2023-August/527141.html,
        2023-March/512460.html. Pointers to the fix commit only.
S-FBSD  FreeBSD freebsd-arm list, 2022-November/002046.html: a dump of the
        firmware's device tree placing RAM at PCIe 0x4_0000_0000. Pointer
        only (findings F1.3).
S-TUSB  TinyUSB (inside the Pico SDK the RP2040 firmware builds with):
        today's de facto HID citation of the firmware; NOT ADMITTED as a
        source for the Pi stack (findings F2.3).

----------------------------------------------------------------------
E. THIS REPOSITORY (d87bc84f)
----------------------------------------------------------------------
Every [REPO] citation in findings.md is file:line at d87bc84f; the sweeps
are in ev_repo_sweep.md.
