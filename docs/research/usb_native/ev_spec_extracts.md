EV_SPEC_EXTRACTS - short quoted extracts behind findings.md, with page
numbers. The documents themselves are not committed (they are their
publishers'; the project's practice, R0460 and ADR-0073 S4). Local copies,
with sha256, are listed in sources.md; their text layers were extracted with
pypdf 5.4.0 into /home/francesco/aminds-build/ref-notes-usb/spectxt/.
Quotations are verbatim from the text layer (hyphenation and line breaks
flattened); "..." marks an omission.

E0 SEARCH LOG (protocol A-i; page lists from the flattened text layer)
  xHCI 1.2c (Intel 868295, October 2025; 600 pages; 0 pages with less than
  20 characters of text):
    "Integrated Hub Implemented"       p.329, p.488
    "Interrupter Enable (INTE)"        p.70, p.263, p.360
    "may be managed by polling"        p.69
    64 KB boundary rule                p.153, p.403, p.428
    "Max Scratchpad Buffers"           p.305, p.306, p.350, p.351, p.405
    "Block Set Address Request"        p.98, p.99, p.100, p.451
    "Context Size (CSZ)"               p.352, p.407, p.411, p.416, p.422-424, p.516
    "64-bit Addressing Capability"     p.352
    the generic word "poll"            p.69, 71, 121, 255, 321, 323, 324, 419,
                                       496, 522, 524 (only p.69 is about
                                       managing the controller without
                                       interrupts; the others are port
                                       "Polling" link states and device polling
                                       intervals)
  HID 1.11 (usb.org, 97 pages; 3 near-empty: cover and blank pages):
    "Set_Protocol"   p.4 (contents), 64, 73, 84, 85, 87, 96
    "Set_Report"     p.4, 20, 42, 62, 72, 84, 85, 97
    "Set_Idle"       p.4, 62, 63, 84, 85, 96, 97
    "Boot Interface Subclass" p.18
    "B.1 Protocol 1" p.4, 69;  "B.2 Protocol 2" p.4, 71
    "LED"            p.33, 39, 42-44, 68-70, 72, 79, 84, 85, 89, 92, 96
    "Caps Lock"      p.85
  HID Usage Tables 1.7 (441 pages; 0 near-empty): not searched here (owed).
  BCM2711 ARM Peripherals rel. 4: "PCIe", 19 occurrences in the text layer,
    every one an address-map, DMA-reach or interrupt-routing row (E4).

E1 xHCI 1.2c p.69, section 4.2 "Host Controller Initialization", footnotes:
  "5Refer to the PCI spec for the initialization and use of MSI or PIN
  interrupt mechanisms 6A Chip Hardware Reset may be either a PCI reset input
  or an optional power-on reset input to the xHC. 7Interrupts are optional.
  The xHC may be managed by polling Event Rings."

E2 xHCI 1.2c p.329, section 4.24.2.1 (Root Hub Port to External Port
  Assignment), the case of integrated hubs:
  "The USB2 xHCI Supported Protocol Capability Integrated Hub Implemented
  (IHI) flag shall be '1'. When Integrated Hub(s) are not implemented: There
  shall be a 1:1 mapping between xHC Root Hub ports and xHC External Ports"

E3 xHCI 1.2c p.403, the data-structure boundary rule:
  "software shall ensure that no interface data structure with a Max Size
  less than or equal to 64KB spans a 64KB boundary, and that no interface
  data structure with a Max Size less than or equal to PAGESIZE spans a
  PAGESIZE boundary."
  xHCI 1.2c p.2 (the document's terms): "NO LICENSE, EXPRESS OR IMPLIED, BY
  ESTOPPEL OR OTHERWISE, TO ANY INTELLECTUAL PROPERTY RIGHTS IS GRANTED BY
  THIS DOCUMENT." ... "Copyright (C) 2008-2025 Intel Corporation. All rights
  reserved."

E4 BCM2711 ARM Peripherals, release 4 (2022-01-18):
  p.4: "(The PCIe address range covers 8GB, but the Main peripherals ...)"
  p.64: "DMA channel 11 is additionally able to access the PCIe interface."
  p.88, 6.2.5 ETH_PCIe interrupts, Table 103: 15 PCIE_0_INTA, 16 PCIE_0_INTB,
    17 PCIE_0_INTC, 18 PCIE_0_INTD, 20 PCIE_0_MSI, 48 USB0_XHCI_0. What
    USB0_XHCI_0 is wired to is not stated on that page; Circle has a separate
    "internal controller" path for the BCM2711 (USE_XHCI_INTERNAL, used on
    the CM4 with otg_mode=1, include/circle/sysconfig.h:178-189 at Step51.1.1)
    [HYP], so it is probably the SoC's own xHCI, not the VL805 [INF].
  p.89: "Note that the 57 individual ETH_PCIe interrupts aren't routed to the
    legacy interrupt controller, only VC peripheral IRQ 58 (the OR-ed
    version) is available."

E5 HID 1.11 p.69-70, Appendix B "Boot Interface Descriptors":
  p.69: "The HID Subclass 1 defines two descriptors for Boot Devices.
    Devices may append additional data to these boot reports, but the first
    8 bytes of keyboard reports and the first 3 bytes of mouse reports must
    conform to the format defined by the Boot Report descriptor"
  p.70: "The following table represents the keyboard output report (1 byte).
    Bit Description 0 NUM LOCK 1 CAPS LOCK 2 SCROLL LOCK 3 COMPOSE 4 KANA 5 to
    7 CONSTANT ... The LEDs are absolute output items. This means that the
    state of each LED must be included in output reports (0 = off, 1 = on)."

E6 HID 1.11 p.84, Appendix F.3 "Boot Keyboard Requirements":
  "The Boot Keyboard shall support the Set_Idle request."
  "The Boot Keyboard shall not maintain CAPS LOCK, NUM LOCK, SCROLL LOCK,
  COMPOSE, or KANA LED states without explicit Set_Report (Output) requests
  from the system."
  "The Boot Keyboard shall support the Set_Protocol request."
  "The Boot Keyboard shall, upon reset, return to the non- boot protocol
  which is described in its Report descriptor."
  p.1: "(C)1996-2001 USB Implementers' Forum - All rights reserved."

E7 Raspberry Pi documentation, commit 97485d9742bcd15765f208d8c01735d74d542650
  (CC BY-SA 4.0, (C) Raspberry Pi Ltd):
  documentation/asciidoc/computers/raspberry-pi/usb-bus-on-raspberry-pi.adoc:34
    "Raspberry Pi 4 offers two USB 3.0 ports and two USB 2.0 ports which are
    connected to a VL805 USB controller. The USB 2.0 lines on all four ports
    are connected to a single USB 2.0 hub within the VL805. This limits the
    total available bandwidth for USB 1.1 and USB 2.0 devices to that of a
    single USB 2.0 port."
  documentation/asciidoc/computers/raspberry-pi/boot-eeprom.adoc:315-316
    "vl805.bin ... The VLI805 USB firmware EEPROM image - Raspberry Pi 4B
    revision 1.3 and earlier only."
  rpi-eeprom 439fc2e9 (BSD-3-Clause), rpi-eeprom-update:743-747, in words:
    the script sets HAVE_VL805_EEPROM to 1 only when the board type is 17
    (Pi 4B) and the board revision is below 4.
