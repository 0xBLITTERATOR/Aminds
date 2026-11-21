USB INPUT ON THE PI 4'S OWN CONTROLLER: GATE 0-STYLE RESEARCH RECORD
=====================================================================

Standing: Research (Roadmap v2.2 Section 6). No Gates, no Freeze, may be
discarded. No src/ change. Nothing was run on the board. Non-normative: the
Manifest, the Roadmap, the ADRs and the active state file win (Manifest
Section 11.1).

Date: 2026-11-21. Branch research-usb-native, from origin/main d87bc84f.
Model in force: Opus 5.5 (claude-opus-5-5), the session's model; the
repository's .claude/settings.json carries no model pin (CLAUDE.md, "Where
things live"). Two read-only research subagents ran on the same model for the
external clones and downloads (Circle; Linux, U-Boot and the web sources).
Their working notes are kept OUTSIDE the repository, in
/home/francesco/aminds-build/ref-notes-usb/ (circle_findings.txt,
linux_uboot_web_findings.txt, web/, spectxt/). They describe GPL code in
prose and are not committed, so that nothing close to a line-by-line
paraphrase enters the tree. Every claim below that rests on them was
re-checked by the session at the pinned clone where it says "spot-checked".

Files of this record:
  findings.md  this record (cited F n.m)
  sources.md   every source: URL, version or commit, licence, grade, use
  domande.md   the questions for Francesco, in Italian, with recommendations
  ev_repo_sweep.md     the repository searches, their hits and dispositions
  ev_spec_extracts.md  short quoted extracts with page numbers (xHCI 1.2c,
                        HID 1.11, BCM2711, Raspberry Pi documentation)

Tags used: [PRIMARY] a specification or datasheet proposed as ground truth
(not yet admitted: see F2); [VENDOR] official Raspberry Pi documentation or
tooling; [HYP] hypothesis-grade implementation source (Linux, U-Boot, Circle),
read and cited, never copied; [REPO] this repository at d87bc84f; [INF] the
session's inference, not a sourced fact; [UNKNOWN] not settled by any source
consulted.


0. THE QUESTION AND THE DECISION ALREADY TAKEN
----------------------------------------------

Francesco, 2026-11-21: drop the RP2040 Pico and use the Pi 4's own USB
controller for keyboard, mouse and joystick; how many releases; evaluate
Circle. Two options were put to him: (a) link Circle as a library, advised
against; (b) consult Circle as a reference at a pinned commit, never copying
code. His answer, as received: "ok prepara la ricerca di Gate 0, decisione b".

So: Circle is consult-only. Aminds writes its own code. No line of Circle,
Linux or U-Boot is copied, translated or paraphrased line by line into the
repository. This record describes their SEQUENCES at the level of design, in
the session's words, with file:line citations at pinned commits.

Why (a) stays rejected, restated with its sources:
- Circle is GPL-3.0-or-later (its LICENSE; file headers "either version 3 of
  the License, or (at your option) any later version", e.g.
  lib/bcmpciehostbridge.cpp:13-15 at Step51.1.1) [HYP, spot-checked]; Aminds
  has no licence yet, the decision being the maintainer's
  (Aminds_Development_Manifest_v2.2.md:341-343) [REPO].
- The third-party code policy admits FatFs alone and "sets no precedent"
  (docs/guides/GATE0_RESEARCH_PROTOCOL.md, "Third-party code in the image")
  [REPO].
- Circle brings its own boot, memory map, MMU tables (Device-nGnRnE coherent
  region, include/circle/memorymap64.h:59-62, lib/memory64.cpp:183-185), GIC
  interrupt dispatch (the xHCI is interrupt-driven, GIC SPI 143,
  include/circle/bcm2711int.h:61) and scheduler, each of which collides with
  boot.S, mmu.c, the SMP substrate (ADR-0074..0084) and ADR-0008's boundary
  [HYP; REPO].


1. THE HARDWARE PATH ON THE PI 4, PER SOURCE CLASS
---------------------------------------------------

F1.1 THE CHAIN. ARM cores -> BCM2711 PCIe root complex (one lane) -> VIA
VL805 (PCIe device, xHCI host controller) -> its root hub ports -> a USB 2.0
hub INSIDE the VL805 -> the four USB-A connectors' USB 2.0 lines -> the
keyboard, mouse and joystick (low- or full-speed devices).
- [VENDOR] "Raspberry Pi 4 offers two USB 3.0 ports and two USB 2.0 ports
  which are connected to a VL805 USB controller. The USB 2.0 lines on all four
  ports are connected to a single USB 2.0 hub within the VL805."
  (raspberrypi/documentation 97485d97,
  documentation/asciidoc/computers/raspberry-pi/usb-bus-on-raspberry-pi.adoc:34)
  [spot-checked].
- [PRIMARY, BCM2711 ARM Peripherals rel. 4, 2022-01-18] the PCIe block
  appears only in the address map (p.4: "The PCIe address range covers 8GB";
  p.5, Figure 1, PCIe at 0x6_0000_0000..0x7_FFFF_FFFF) and in the interrupt
  routing (p.88, section 6.2.5, Table 103: PCIE_0_INTA..INTD = ETH_PCIe L2
  IRQs 15..18, PCIE_0_MSI = 20; p.89: "the 57 individual ETH_PCIe interrupts
  aren't routed to the legacy interrupt controller, only VC peripheral IRQ 58
  (the OR-ed version) is available"). It has no PCIe register chapter: 19
  occurrences of "PCIe" in its text layer, all address-map, DMA-reach (p.64,
  DMA channel 11 "is additionally able to access the PCIe interface") or
  interrupt rows (ev_spec_extracts.md E4) [spot-checked].
- [PRIMARY-candidate, none public] the VL805 has no public datasheet; VIA
  Labs' product page states 4 ports, xHCI 1.0, PCIe 2.0 x1 (sources.md
  S-VL805). An unofficial copy circulating on a forum has unknown provenance
  and is not used.
- The reduced schematic (RP-008345-DS-1, 2019-06-18) does not show the VL805
  or the USB connectors; it shows the "1V05_VLI" rail only (agent note,
  ref-notes-usb/linux_uboot_web_findings.txt) [VENDOR].

F1.2 PCIe ROOT COMPLEX BRING-UP. No primary source describes it (F1.1). The
three implementation sources agree on one sequence, and they are NOT three
independent witnesses (F2.4): Circle's bridge says it "has been ported from
the Linux driver" (lib/bcmpciehostbridge.cpp:4-7 at Step51.1.1). The sequence,
in the session's words [HYP: Linux v6.12 drivers/pci/controller/
pcie-brcmstb.c, U-Boot v2026.10 drivers/pci/pcie_brcmstb.c, Circle
lib/bcmpciehostbridge.cpp:405-734]:
  1. Register block at ARM physical 0xFD50_0000, 0x9310 bytes long (Linux DT
     bcm2711.dtsi:555-557, reg <0x0 0x7d500000 0x9310>, translated through
     the scb ranges at :552-553; Circle include/circle/bcm2711.h:67)
     [spot-checked both].
  2. Assert the bridge reset and PERST# (two bits of one software-init
     register), wait on the order of 100 us, release the bridge reset, take
     the SerDes out of its low-power state, wait again. Linux asserts PERST#
     explicitly on BCM2711 because "some bootloaders may deassert it"
     (pcie-brcmstb.c:1043-1050) [spot-checked].
  3. Configure the bus interface (SCB access enable, configuration
     read-unsupported mode, burst size), program the inbound window (RC_BAR2,
     size encoded as log2(size) - 15) and disable the other two inbound BARs,
     clear and mask the controller's own interrupt block, limit the link
     speed (Circle: Gen 2).
  4. Release PERST#, wait a fixed 100 ms (Linux cites "PCIe CEM
     specification sections 2.2, PCIe r5.0, 6.6.1"), then poll the link
     status for up to another 100 ms; link-up is two status bits (data link
     active and PHY link up) of one status register, and a third bit says
     root-complex mode (pcie-brcmstb.c:1271-1301) [spot-checked].
  5. Only after link-up: program the outbound window, fix the bridge's class
     code to PCI-to-PCI bridge (0x060400), then configure the bridge's bus
     numbers (secondary = subordinate = 1) and memory window, and enable
     memory and bus-master on bridge and device.
  6. Configuration space: bus 0 is the root complex's own registers; any
     other bus is reached by writing an index (bus, device, function) to an
     index register and accessing a data window. "An access to our HW w/o
     link-up will cause a CPU Abort" (pcie-brcmstb.c:714-716) [spot-checked].
  7. The VL805 is at bus 1, device 0, function 0, class 0x0C0330 (xHCI)
     (Circle include/circle/usb/xhciconfig.h:31-36) [spot-checked]; its BAR0
     is programmed to PCIe address 0xF800_0000.

F1.3 THE ADDRESS WINDOWS AND THE DMA LIMITS.
- Outbound (CPU -> PCIe): CPU 0x6_0000_0000 -> PCIe 0xF800_0000, 64 MB
  (Linux DT bcm2711.dtsi:577-578; Circle memorymap64.h:84-86) [HYP,
  spot-checked in Linux]. It sits inside the datasheet's PCIe range (F1.1)
  [PRIMARY, consistent]. So the xHCI's registers appear at CPU
  0x6_0000_0000.
- Inbound (device DMA -> RAM): the upstream DT maps PCIe 0 -> CPU 0 with size
  0xC000_0000 and says "The wrapper around the PCIe block has a bug
  preventing it from accessing beyond the first 3GB of memory"
  (bcm2711.dtsi:579-585) [HYP, spot-checked]. Circle: "memory >= 3 GB is not
  safe to be DMA-able and is not used" (memorymap64.h:75-77) [HYP,
  spot-checked]. A secondary report (FreeBSD list, sources.md S-FBSD) says
  the firmware's own DT places RAM at PCIe 0x4_0000_0000; U-Boot copies the
  firmware's dma-ranges and applies its offset (board/raspberrypi/rpi/
  rpi.c:617-621) [HYP].
- For THIS board: 1 GB of RAM, every byte of it below 0x4000_0000, inside
  either mapping [INF from the two mappings]. No bounce buffer is needed.
  Because Aminds programs RC_BAR2 itself, it chooses the mapping; the
  identity mapping (PCIe address = CPU physical address) is the simplest and
  is the upstream DT's [INF]. The probe (F6) confirms it by the first DMA
  round trip.
- Coherence: the upstream DT's PCIe node carries no dma-coherent property
  (bcm2711.dtsi:555-586, read whole) [HYP]; U-Boot's 2020 Enable-Slot
  timeout was fixed by a cache flush of the scratchpad array (commit
  61293f51, F6 U1) [HYP]; Circle maps its xHCI structures uncached
  (memory64.cpp:183-185) and cleans/invalidates its data buffers by hand
  (lib/usb/xhciendpoint.cpp:283, :341, :367, :437) [HYP]. Three
  implementations treat PCIe DMA as NOT coherent with the A72's caches; no
  primary source says either way [UNKNOWN, treated as non-coherent].

F1.4 THE VL805 FIRMWARE AND THE MAILBOX TAG.
- Tag value 0x00030058, name NOTIFY_XHCI_RESET:
  Linux include/soc/bcm2835/raspberrypi-firmware.h:93 [HYP]; U-Boot
  arch/arm/mach-bcm283x/include/mach/mbox.h:511 [HYP]; Circle
  include/circle/bcmpropertytags.h:48 [HYP, spot-checked]; and already in
  this repository's own source extract
  releases/R0463_SD_Storage_Path/docs/sources/
  vendor_firmware_tags_and_emmc2_driver.txt:76 [REPO, spot-checked].
- Payload: one 32-bit word, the PCIe device address encoded as
  bus << 20 | device << 15 | function << 12, i.e. 0x0010_0000 for the VL805
  (Linux drivers/reset/reset-raspberrypi.c:26-66, hard-wired 0x100000;
  U-Boot arch/arm/mach-bcm283x/msg.c:213-249; Circle
  lib/usb/xhcidevice.cpp:144-150, spot-checked). The request length field
  differs (Linux 0, U-Boot and Circle 4) [HYP, a recorded dissent; F2.4].
- When: after every PCIe fundamental reset (PERST#) and before the xHCI's
  registers are touched. Delay after it: Linux 200-1000 us "Wait for vl805 to
  startup" (reset-raspberrypi.c:57-58); U-Boot 200 us; Circle none [HYP].
- The official mailbox property wiki does NOT list the tag (page last edited
  2023-12-07; it lists the board, clock, power, framebuffer and other tags)
  [VENDOR]; adjacent to that silence, the only descriptions of the tag are
  the three GPL implementations and the comment in Linux that the firmware
  is loaded "from an EEPROM or, if not present, by VideoCore" [HYP].
- Does a Rev 1.5 board need it? [VENDOR] "vl805.bin ... Raspberry Pi 4B
  revision 1.3 and earlier only" (boot-eeprom.adoc:315-316, spot-checked);
  rpi-eeprom-update: a Pi 4B (type 17) with revision < 4 has a dedicated
  VL805 EEPROM, otherwise not (rpi-eeprom-update:743-747, spot-checked).
  So a Rev 1.5 board has NO dedicated VL805 EEPROM and the VL805's firmware is
  loaded by the VideoCore on request: the notify is MANDATORY after every
  PERST# [INF, from two vendor statements; confirmed only by the probe].
- The firmware version it loads is whatever the bootloader EEPROM carries;
  the release notes record VL805 firmware 0x138C0 fixing split-transaction
  handling (rpi-eeprom release notes, 2023-01-04) [VENDOR]; downstream Linux
  enables VLI_HUB_TT_QUIRK only below 0x0138C0, read at PCI config offset
  0x50 (raspberrypi/linux rpi-6.12.y dcc3a57b,
  drivers/usb/host/xhci-pci.c:464-473) [HYP]. The version on Francesco's
  board is [UNKNOWN]; the probe reads it (F6).
- The board's revision code: the official table has no row for a 1 GB
  revision 1.5 (revision-codes.adoc) [VENDOR]; the board itself answers
  (mailbox "get board revision") [UNKNOWN until read].

F1.5 THE VL805'S ROOT PORTS, AND WHY A HUB DRIVER IS MANDATORY.
- Circle records the Supported Protocol capabilities it read from the
  VL805: "USB2: Port 1, HSO=1, IHI=1 ..." and "USB3: Port 2-5"
  (xhciconfig.h:74-79), and treats port 1 as the only USB 2 port
  (:88-89) [HYP, spot-checked].
- [PRIMARY, xHCI 1.2c p.329, section 4.24.2.1] with integrated hubs "The USB2
  xHCI Supported Protocol Capability Integrated Hub Implemented (IHI) flag
  shall be '1'"; without them, root-hub ports map 1:1 to external ports
  (ev_spec_extracts.md E2).
- [VENDOR] the single USB 2.0 hub inside the VL805 (F1.1).
- Consequence [INF from the three]: every low- and full-speed HID device
  reaches software through the VL805's internal high-speed hub. The host
  stack must therefore enumerate a hub (hub class requests, port power,
  port reset, port status change) and run every keyboard, mouse and
  joystick transfer as a split transaction through that hub's transaction
  translator (TT): the xHC does the splits, but the slot context must name
  the TT hub slot and port. This is the largest item the original estimate
  did not name. Downstream Linux carries a VL805 quirk precisely there
  (VLI_HUB_TT_QUIRK: a full-speed transfer through the internal hub's TT
  started late in microframe 7 can babble, below firmware 0x0138C0) [HYP].
- The USB 3 ports' SuperSpeed lanes are irrelevant to HID [INF].

F1.6 THE xHCI SUBSET AN HID-ONLY HOST NEEDS. Ground truth: xHCI 1.2c
(Intel document 868295, October 2025, 600 pages, text layer on every page,
0 near-empty pages) [PRIMARY-candidate]. The VL805 reports HCIVERSION 0x100
(Circle requires exactly 0x100, xhciconfig.h:49, xhcidevice.cpp:171-179)
[HYP]: a 1.0 controller read against the 1.2c text, so any 1.1/1.2 feature
must be taken only when its capability bit says so [INF; the 1.0 revision was
not located on Intel's site, F2.1].
  - Controller: capability, operational, runtime and doorbell register
    spaces; wait for Controller Not Ready to clear; reset; MaxSlotsEn; the
    Device Context Base Address Array (entry 0 = the scratchpad buffer
    array when the controller asks for scratchpad pages; HCSPARAMS2); one
    command ring (a Link TRB with Toggle Cycle at its end); one event ring of
    one segment with its Event Ring Segment Table; Run/Stop.
  - Polling, no interrupt: "Interrupts are optional. The xHC may be managed
    by polling Event Rings." (xHCI 1.2c p.69, footnote 7 of the
    initialization sequence, section 4.2; ev_spec_extracts.md E1)
    [PRIMARY-candidate]. The consumer recognises a new event by its cycle
    bit and advances the Event Ring Dequeue Pointer.
  - Ports: power, reset (USB 2 protocol ports are reset by software; USB 3
    ports train on their own, p.329 context), connect status change, speed
    from PORTSC.
  - Per device: Enable Slot; Address Device (the xHC issues SET_ADDRESS);
    the default control endpoint (Setup / Data / Status TRBs); Evaluate
    Context when a full-speed device's EP0 max packet size differs from 8;
    Configure Endpoint for each interrupt IN endpoint (and, for a hub, the
    Hub/MTT/TT-think-time slot fields); Normal TRBs on interrupt IN; Disable
    Slot on disconnect.
  - Error paths needed even for HID: a stalled control request (STALL on an
    unsupported GET_DESCRIPTOR or SET_IDLE) needs Reset Endpoint and Set TR
    Dequeue Pointer; Circle added that recovery only in Step51.1.1
    (xhciendpoint.cpp:465-483, commit 66bff58c) [HYP].
  - Not needed: isochronous, bulk streams, USB 3 link power management,
    MSI/MSI-X, multiple interrupters, the USB 3 ports.
  - VL805 quirks named by downstream Linux: TRB_OVERFETCH (reads past a
    segment end; allocate double-size segments), EP_CTX_BROKEN_DCS (use the
    TRB's cycle bit, not the endpoint context's), AVOID_DQ_ON_LINK (never
    point a dequeue pointer at a Link TRB), VLI_HUB_TT_QUIRK (F1.5), a 40-bit
    DMA mask (xhci-pci.c:464-473 at dcc3a57b) [HYP]; mainline v6.12 sets only
    RESET_ON_RESUME and LPM_SUPPORT for VIA 0x3483 [HYP]. These are
    hypotheses to design around, each confirmed or not on the board.

F1.7 THE USB 2.0 AND HID 1.11 SUBSETS.
- USB 2.0 (usb.org, package of 2025-06-03) [PRIMARY-candidate]: chapter 9
  (standard requests and descriptors), chapter 11 (hubs; the TT) and the
  speed rules. LOCATED, NOT READ in this record: an on-topic source
  dispositioned "not read" is a finding the first release's Gate 0 must
  resolve before its Gate 2 (protocol A-ii). The session's recollection of
  its interval and timing figures is not cited.
- HID 1.11 (usb.org, 97 pages, three near-empty text pages) [PRIMARY-
  candidate], read for:
  - Appendix B (p.69-70): the boot keyboard report, 8 bytes (modifier byte,
    reserved byte, six keycodes) and the keyboard OUTPUT report, 1 byte, bit
    1 = CAPS LOCK; "The LEDs are absolute output items" (E5).
  - Appendix F.3 (p.84): a boot keyboard "shall support the Set_Idle
    request", "shall not maintain CAPS LOCK, NUM LOCK, SCROLL LOCK, COMPOSE,
    or KANA LED states without explicit Set_Report (Output) requests from
    the system", "shall support the Set_Protocol request", and "shall, upon
    reset, return to the non-boot protocol" (E6).
    Consequence: a Pi host must send SET_PROTOCOL(boot) to every boot
    keyboard and mouse interface after enumeration, or parse the report
    descriptor; and it must send SET_REPORT(Output) to light Caps Lock.
  - The HID Usage Tables 1.7 (2026-01-27, 441 pages) [PRIMARY-candidate]:
    the keyboard page 0x07 is what am_keymap.c maps from; not re-read here.
- What the RP2040 does today [REPO]: TinyUSB initialises HID devices in boot
  protocol (firmware/rp2040/src/main.c:325-333, its comment quoting TinyUSB's
  hid_host.h) and the firmware calls tuh_hid_set_protocol(BOOT) for mice;
  gamepads (HID_ITF_PROTOCOL_NONE) get no set_protocol (:340-342); it sends
  NO output report: there is no reverse channel (packet contract section 1:
  "A reverse channel (e.g. a future keyboard-LED write) is reserved, out of
  scope for v1"), so the USB keyboard's Caps Lock LED stays dark while the
  Amiga's lock works. The firmware's own HID layout citations are to
  TinyUSB, because "No USB HID specification exists in this repository"
  (firmware/rp2040/include/am_mouse_report.h:12-16;
  am_hid_descriptor.h:24-30).
- Joysticks and gamepads: no boot protocol exists for them (HID 1.11 defines
  boot subclass protocols 1 keyboard and 2 mouse only, Appendix B, p.69);
  they are read through their report descriptor. The RP2040 already does
  this with its own walker (am_hid_descriptor.c, the hat and two buttons,
  C-PAD1; the axes through the quarter-travel threshold, C-PAD2) and one
  stored descriptor for the Speedlink Competition Pro (0079:181C), which on
  the Pico "DROPS OFF THE BUS the moment the host asks for its HID report
  descriptor" (am_pad_quirk.h:7-12) [REPO]. Whether it does the same on the
  VL805 is [UNKNOWN].
- Circle's choices for the same subset [HYP]: boot protocol for boot
  keyboards, report protocol with its own descriptor parser for mice
  (lib/usb/usbhiddevice.cpp:121-135; usbmouse.cpp:64-110); no SET_IDLE
  anywhere; LEDs by a synchronous SET_REPORT outside interrupt context
  (usbkeyboard.cpp:178-191); vendor-specific drivers for Xbox, PlayStation,
  Switch Pro and 8BitDo pads by VID:PID, the rest through a generic report
  parser (usbdevicefactory.cpp:141-182). Xbox 360/One pads are not HID class
  devices in Circle's factory (they are matched by VID:PID to their own
  drivers) [HYP].


2. SOURCES, FOR HIS RULING (detail per source in sources.md)
--------------------------------------------------------------

F2.1 WHAT IS PUBLIC AND CITABLE.
- xHCI 1.2c, Intel 868295, October 2025: public download, no registration
  (cdrdv2.intel.com/v1/dl/getContent/868295); "Copyright (C) 2008-2025 Intel
  Corporation. All rights reserved"; "NO LICENSE, EXPRESS OR IMPLIED ... IS
  GRANTED BY THIS DOCUMENT" (p.2). The 1.2 of the brief is 1.2c today; rev
  2.0 is also listed by Intel (868296). Rev 1.0, the VL805's, was not
  located.
- USB 2.0 (usb_20_20250603.zip), HID 1.11 (hid1_11.pdf, "(C)1996-2001 USB
  Implementers' Forum - All rights reserved"), HID Usage Tables 1.7
  (hut1_7.pdf): public on usb.org.
- BCM2711 ARM Peripherals, release 4: public; already Manifest
  Section 4.3.1 host-platform ground truth (Manifest :712-713). Silent on
  PCIe registers (F1.1).
- Raspberry Pi documentation (CC BY-SA 4.0) and rpi-eeprom (BSD-3-Clause):
  public, vendor.
- The mailbox property wiki: public; silent on the tag (F1.4).
- Linux v6.12 (GPL-2.0, pcie-brcmstb.c GPL-2.0+), raspberrypi/linux
  rpi-6.12.y (GPL-2.0), U-Boot v2026.10 (GPL-2.0 / GPL-2.0+), Circle
  Step51.1.1 (GPL-3.0-or-later): public source.
- NOT obtained: a VL805 datasheet (none public); the PCI Express Base and
  CEM specifications and the PCI configuration-header layout (PCI-SIG
  documents; not located publicly in this research, believed to be
  distributed to members: to be verified, not assumed). The header layout
  (BARs, command register, bridge bus numbers) is therefore available only
  through the implementations [HYP] unless a public source is found.

F2.2 THE LICENCE IMPLICATIONS OF READING [INF; not legal advice; the ruling
is Francesco's].
- GPL-2.0, GPL-2.0+, GPL-3.0-or-later bind copying, modifying and
  distributing the code and works based on it. Reading the code to learn a
  sequence, and writing independent code from primary specifications plus
  facts learned (register offsets, bit positions, the tag value), is not
  copying. The risk is a derived work by close paraphrase, which is why this
  record stays at design level and keeps the detailed notes outside the tree
  (section 0). Discipline proposed for every release: the implementation is
  written from the primary specifications; the [HYP] sources are cited only
  for facts no primary source carries (the BCM2711 PCIe register block, the
  tag, the VL805 quirks), each fact cited, never a code shape.
- CC BY-SA 4.0 (Raspberry Pi documentation): a short quotation with
  attribution in a research record; nothing adapted.
- BSD-3 (rpi-eeprom): a fact quoted from a script; no code taken.
- Intel and usb.org documents: "all rights reserved"; the project already
  commits short attributed excerpts of rights-reserved Arm documents
  (R0460's docs/sources, ADR-0073 S4); the same practice is proposed.
  Whether a software driver for a third-party xHC falls under any Intel xHCI
  adopter terms is [UNKNOWN] (an implementer's agreement exists for the
  specification, per Intel's page; its scope was not read).
- None of these readings constrains the licence Aminds will choose
  (Manifest 1.9.1), provided nothing is copied [INF].

F2.3 THE GRADES PROPOSED (the ruling is his; precedents cited).
- xHCI 1.2c, USB 2.0, HID 1.11, HUT 1.7: PROPOSED primary for host-platform
  USB questions (the controller's programming model; the bus protocol; the
  HID class), by ADR-0073 S0's route: admitted under Manifest 4.3.1's
  "additional information sources ... when their reliability is evaluated",
  no Manifest text change (ADR-0073 S0, docs/adr/0073-smp-substrate-
  sources.md:50-62, did exactly this for the A72 TRM and the GIC documents).
  Reliability: each is the body that defines the interface; their limit is
  that they describe the standard, not this controller's deviations (F1.6
  quirks).
- BCM2711 ARM Peripherals: already primary; authoritative on the address
  map and interrupt routing; silent on PCIe registers.
- Raspberry Pi documentation and rpi-eeprom: PROPOSED secondary vendor
  evidence, for board facts only (which board has which EEPROM; the hub in
  the VL805), on ADR-0060 S4's terms (vendor-published description
  artifacts, pinned, quoted, never copied), whose scope today is EMMC2 only
  (docs/adr/0060-platform-input-sources-and-third-party-code.md:313-332): an
  extension.
- Linux mainline v6.12, raspberrypi/linux rpi-6.12.y, U-Boot v2026.10,
  Circle Step51.1.1: PROPOSED hypothesis-grade, for (i) the BCM2711 PCIe root
  complex registers and bring-up order, (ii) the NOTIFY_XHCI_RESET tag and
  its payload, (iii) the VL805 quirks, (iv) the PCI configuration-header
  layout while no public PCI-SIG text is found; read and cited at the pins,
  never copied, every fact confirmed by observation on the board before it
  becomes an architectural dependency (Manifest :719-723). Precedents:
  ADR-0060 S4 admitted Linux for EMMC2 only; ADR-0073 S5 says any other
  Linux use "needs asking" (docs/adr/0073-smp-substrate-sources.md:164-176);
  ADR-0027 A1 admitted WinUAE and vAmiga as hypothesis-grade (protocol,
  "An admitted secondary source").
- Not admitted by this proposal: TinyUSB as a source for the Pi stack
  (today it is the RP2040's compiled-in library and its de facto HID
  citation, F1.7); forums and mailing lists beyond a pointer to a commit;
  the unofficial VL805 datasheet copy.

F2.4 FAMILY B: WEIGHING THE IMPLEMENTATION SOURCES.
- Independence is not presumed. Circle's PCIe bridge is ported from Linux
  (F1.2); U-Boot's driver follows the same register names and order
  (agent note) [HYP]. On PCIe the three are ONE lineage (Broadcom's Linux
  driver), so their agreement is one witness, not three. On the xHCI side,
  Circle's code is its author's own, "inspired by" the Linux xHCI driver
  among others (lib/usb/README) [HYP]; it is a second witness only for what
  the xHCI specification itself does not fix.
- The one recorded dissent: the tag's request length (Linux 0; U-Boot and
  Circle 4; F1.4). Abstention-free resolution is not possible from code; the
  board decides (does the VL805 answer after each form?).
- The one primary statement against which the PCIe lineage can be checked:
  the datasheet's address map (outbound window inside 0x6_0000_0000..
  0x7_FFFF_FFFF: consistent) and interrupt table (INTA = 15, MSI = 20 in the
  ETH_PCIe L2 block: consistent with the DT's separate "pcie" and "msi"
  lines; Linux bcm2711.dtsi:562-573) [PRIMARY vs HYP].


3. TODAY'S DESIGN, AND WHAT A USB PATH MUST LEAVE UNCHANGED [REPO]
------------------------------------------------------------------

F3.1 THE DECIDED SHAPE. ADR-0034 D1 (ratified 2026-08-29) adopted variant
B: "an RP2040 that decodes HID and emits a fixed-format event stream; the Pi
consumes events, not a bit-level wire" (docs/adr/0034-keyboard-serial-input-
and-external-input-offload.md:115-125). Its Alternatives (:80-111) are A (an
RP2040 wire-protocol emulator) and C (GPIO-native with a real Amiga
keyboard). A Pi-native USB stack was NOT among them: the only text that
weighs it is Annex A.4, "The USB stack - the hardest bare-metal subsystem -
moves entirely off the Pi" (ANNEX_Reactivity_Mechanisms.md:137-141), and the
latency annex, "the USB stack - which on bare-metal Pi 4 is also the hardest
subsystem to write" (ANNEX_Latency_Budget_Platform_Output.md:92-93). D1's
own rationale ("B is the only candidate that natively solves USB") is
therefore true of the three alternatives it weighed, and a fourth is now
asked for. D1 says "no release may reintroduce wire-level sampling on the
Pi without reopening this ADR" (:124-125): a USB stack is not wire-level
sampling, but it does move the HID decode, which D1 places on the RP2040.
ADR-0002 (:15-45) rejected the Pi 5 because a first bring-up "may require
bringing up PCIe before anything else works"; here PCIe gates only input,
never the boot or the UART, so that argument does not apply as stated [INF].

F3.2 THE PLACEMENT PRINCIPLE (ADR-0034 D3, :256-262; D5, :291-303). What a
real A500 keyboard MCU owns (keymap, Caps Lock locking, the reset combo)
lives "on the RP2040"; what the Amiga side observes lives in the CIA-A model;
"The dividing line is the D4 packet". ADR-0034 A1 put the mouse's CPI
conversion beside the keymap, on the RP2040 (packet contract section 2, the
PTR_DX row); ADR-0086 D1.1 put the usage-to-host-function table (F12 ->
MENU) there too (packet contract section 2, the HOST row; ADR-0034:289).
The A500 keyboard MCU "owns the lock and its LED" (ADR-0034:213-214, quoting
AHRM node0175).

F3.3 THE PORTABLE C ALREADY WRITTEN. Every firmware unit except main.c
includes only stdint.h, stdbool.h, stddef.h, string.h and the project's own
include/aminds/am_packet.h (the include lines of firmware/rp2040/src/*.c and
include/*.h; ev_repo_sweep.md X3). They are built and tested on the host
by the root CMakeLists.txt:2980-3032 (test_rp2040_firmware, the pad quirk
test, test_am_keymap, test_am_hid_report; 1,341 test lines). The units:
am_keymap (HID usage -> Amiga raw code), am_kbd_state (Caps Lock locking and
the reset combo, ADR-0034 D3.5/D3.6), am_hostmap (F12 -> HOST MENU),
am_hid_report (boot report set -> key edges), am_hid_mount (interfaces ->
keyboard presence), am_mouse_report (boot mouse report -> Amiga counts, the
CPI convention, AM_MOUSE_DEFAULT_CPI 1000 against 200 Amiga counts/inch,
am_mouse_report.h:46-62), am_hid_descriptor (report descriptor walk),
am_pad_report (pad -> SW_STATE), am_pad_quirk (the Competition Pro's stored
descriptor), am_packetizer (events -> 5-byte frames through a byte callback).
1,245 lines of .c and 735 of headers. They move to the Pi UNCHANGED in
behaviour; what does not move is main.c (524 lines; the TinyUSB and Pico
SDK glue: 22 lines naming tuh_/tusb_/pico, its mount and report callbacks,
and the UART transmit).

F3.4 THE PI SIDE THAT MUST NOT CHANGE.
- kbd_input_poll drains uart0 byte by byte into am_input_bridge_byte
  (src/hal/rpi4/kbd_input.c:215-228), called "~28,000 times a second" from
  the guest loop's drain and the wait hooks (kbd_input.c:249; ADR-0086
  Context 9). The bridge (src/hal/am_input_bridge.c) validates frames,
  counts bad frames, and turns a SEQ gap into release-all (packet contract
  section 4).
- The four sinks (kbd_input.c:89-137) run ADR-0086 D2's menu filter, then
  push into the port; only the port's boundary enters the models (ADR-0068
  D3, :195-276; its observer rule, step 2, :204-210 as ADR-0086 amends it).
  The port's host half is single-threaded: count is written by the pushes
  and by port_take (ADR-0068 A1.D1, :854-860). A producer on another core
  may therefore NOT call the pushes [INF from A1.D1].
- The record (ADR-0070): the port's record sink writes the [BI] lines from
  the models' calls (kbd_input.c:187-201), and ADR-0070 rejected "Recording
  the RP2040 packets instead of the models' calls" (docs/adr/0070-board-
  hash-against-host-run.md:203). So the record does not see the transport.
- The link has no flow control: "the Pi cannot hold the RP2040 back"
  (ADR-0068:61-71); 115,200 baud, 5-byte packets, at most 2,304 packets a
  second; one packet takes 5 x 10 bits / 115,200 = 434 us [INF, arithmetic].
  R-KBD-SOTA (SIMD_PATHS_MILESTONE_STATE.md:261): a 16-byte receive FIFO
  fills in about 8.6 ms with the mouse moving, against drain gaps up to
  14,034 us on State of the Art; the depth is unsourced.

F3.5 THE CORES TODAY.
- Core 0: the bus process and every HAL driver, the drain included. Its
  margin: R0558's map put its own work up to 103.8 % of a line at t = 40 on
  Spooky Town, and rule L holds on the shipped stack (CLAUDE.md item 1;
  SIMD_PATHS_MILESTONE_STATE.md row R0559). Nothing may be added to core 0
  per line without measuring it.
- Core 1: Denise's replay (smp_entry.S:242-245, ADR-0080/0081).
- Core 2: the flip worker (smp_entry.S:246-251, ADR-0084 D1.1, :101), and it
  owns the mailbox at runtime: core 0 "closes core 0's mailbox" before
  release-storing ctl.start (ADR-0084:129), and the flip worker posts set
  virtual offset, the vsync tag and the health query through its own
  transport (:103).
- Core 3: IDLE. "core 3 keeps the wfe loop below" (smp_entry.S:247-249,
  :253-258); ADR-0079 D1.3 annotated by ADR-0084: "Core 2 runs the flip
  worker; core 3 stays idle" (docs/adr/0079-cores-allocation-and-schedule-
  contract.md:131). Two claims on it exist, neither live:
  R-PRES-CORE3 (the presentation worker on core 3, proposal C) is HELD, its
  trigger "R0559 and A stacked fail rule L", which did not fire (rule L held,
  R-SPEED-SPOOKY closed 2026-11-16) (SIMD_PATHS_MILESTONE_STATE.md:281);
  R-CLEAN-CORE2 (the picture clean beside the flip on core 2) is PARKED and
  claims core 2, not 3 (:289). So core 3 is free today; giving it to USB
  must be weighed against the held R-PRES-CORE3, and is his decision.
- Every core runs with DAIF masked: SPSR 0x3C5 at boot (smp_layout.h, the
  SMP_SPSR_EL1H comment citing boot.S:110); secondaries clear the generic
  timer's event stream (smp_entry.S:99-106, "no event streams").
  G-GIC is undelivered and trigger-only (SIMD_PATHS_MILESTONE_STATE.md:72,
  :190); R-SMP-ASYNC: asynchronous aborts on a secondary are invisible
  (:115).

F3.6 THE MEMORY MAP TODAY (src/hal/rpi4/mmu.c, R0374; no ADR).
- Flat identity map, 39-bit VA, two attribute types only: Device-nGnRnE and
  Normal write-back (mmu.c:20-28, "two attribute types, and only two").
- 0x0..0xBFFF_FFFF: three 1 GiB Normal blocks; 0xC000_0000..0xFFFF_FFFF:
  2 MiB blocks, Normal below MMU_DEVICE_BASE = 0xFE00_0000 and Device above
  (mmu.c:99-126; mmu.h:76).
- Consequences for USB [INF from the code]:
  (1) the PCIe register block at 0xFD50_0000 lies in the 2 MiB block
      0xFD40_0000..0xFD5F_FFFF, which is mapped NORMAL CACHEABLE today: it
      must become Device before it is touched;
  (2) the outbound window at 0x6_0000_0000 is UNMAPPED (only level-1
      entries 0..3 are valid): a level-1 Device block at entry 24 is needed;
  (3) there is no Normal Non-cacheable attribute: the xHCI's rings and
      contexts need either a third MAIR attribute and a reserved,
      2 MiB-aligned region mapped with it, or cacheable memory with
      explicit maintenance at every hand-over (the project already cleans
      the picture by VA to the PoC, R-CLEAN-CORE2's dc cvac);
  (4) the secondaries use core 0's tables (g_smp_param TTBR0/MAIR/TCR,
      smp_layout.h SMP_P_*), so a mapping change is seen by core 3 with no
      change to the release protocol, and by every image that carries it:
      it belongs under a build option until the switch (D8 precedent of
      ADR-0086).

F3.7 THE MAILBOX. One property-channel transport lives in am_fb_rpi4.c
(mbox_call, :232-273; the buffer g_mbox, :111-112). In a flip-core image the
runtime mailbox belongs to core 2 (F3.5). The xHCI reset notify must
therefore be sent by core 0 during initialisation, BEFORE core 0 closes its
mailbox, or through core 2's transport, which ADR-0084 D3 does not allow
today [INF from ADR-0084:103-132]. A runtime re-initialisation of the VL805
(after a controller error) would need the second route.


4. THE ARCHITECTURE ON AMINDS' SIDE (PROPOSAL; every item is a candidate
   for the first release's Gate 0, not a decision)
--------------------------------------------------------------------------

A1 WHERE THE STACK RUNS: CORE 3, POLLED, NO INTERRUPT.
- Core 3 leaves R0535's idle loop for a USB worker, one branch in smp_idle
  after the core-1 and core-2 branches, under its own build option, as
  ADR-0084 D1.1 did for core 2 [INF, by precedent].
- No GIC: the xHC is run with USBCMD.INTE = 0 and its interrupter's IE = 0,
  and the worker polls the event ring (xHCI 1.2c p.69 note 7, F1.6), as
  U-Boot does on the Pi 4 (xhci-ring.c:435, :461-470 at v2026.10) [HYP]. The
  PCIe INTx line stays unrouted. G-GIC stays trigger-only and nothing is
  unmasked (R-SMP-ASYNC's trigger does not fire).
- Paced, not spinning: a tight poll of a non-cacheable event TRB is a DRAM
  read per iteration, about ten million a second, competing with core 0's
  memory traffic [INF]. Proposed: one poll per line period or slower
  (64 us; events are applied at line boundaries, so faster polling buys
  nothing), paced by the system counter (CNTPCT_EL0, a register read, no
  memory traffic), or by WFE with the generic timer's event stream, which
  R0546's Gate 0 already sourced to DDI 0487 D12.2 "Event streams" and
  declined as "not needed now" (releases/R0546_Flip_Core/docs/
  gate0_research.md:120); smp_entry.S:99-106 clears EVNTEN on secondaries
  today. Added latency: at most one poll period (64 us) against 434 us per
  packet on today's UART (F3.4) [INF, arithmetic].
- Faults stay on core 3: a fault on a secondary is recorded in its late area
  and the core halts (smp_layout.h SMP_L_F_*); the machine on core 0 keeps
  running and only input is lost. Core 0 can report the worker's state on
  the status line [INF from the substrate's design].
- Cost to core 0: the drain reads a ring index instead of the PL011 flag
  register, at the same call sites; its cost per call is [UNKNOWN] and is
  measured with the core-0 probe (ADR-0085 A4) before any default switch.
  Cost to core 3: unbounded within its own core; the HID logic of F3.3 is a
  few hundred instructions per report [INF].
- Core 3's memory traffic and the VL805's DMA (at most one interrupt-IN
  completion per device per bInterval) are small against the bus process's
  [INF]; the acceptance must read rule L on Spooky Town with USB on (P6).

A2 THE HAND-OFF: A VIRTUAL WIRE CARRYING THE SAME FRAMES.
- Core 3 runs the portable units of F3.3 unchanged, from HID report to
  am_packetizer, whose byte callback writes into a single-producer,
  single-consumer byte ring in shared memory (core 3 the only writer of the
  data and the tail, core 0 the only writer of the head; release/acquire
  ordering; ADR-0079 D2.3's "one writer per cell").
- kbd_input_poll drains that ring into am_input_bridge_byte exactly as it
  drains uart0 today. Everything downstream is byte-for-byte today's path:
  the bridge's validation, its counters, the SEQ-gap release-all, the four
  sinks, ADR-0086 D2's filter and F12's HOST packet, the port's boundary,
  the observer, the record sink and its [BI] lines, the Oracle.
- Ring overflow: the producer drops the frame; the next frame's SEQ shows
  the gap and the bridge releases all keys, which is today's documented
  answer to a lost packet (packet contract section 4) [INF: same semantics,
  no new rule]. Better still is backpressure, which the UART never allowed
  (F3.4): the worker can stop re-arming an interrupt-IN endpoint while the
  ring is full, and the device then waits (NAK) [INF; a Gate 0 choice].
  The ring's depth is the release's to size; it removes R-KBD-SOTA's
  16-byte FIFO bound by construction [INF].
- Rejected: core 3 calling the port's pushes (the host half is
  single-threaded, F3.4); core 3 sending raw HID reports for core 0 to decode
  (moves the decode's cost onto core 0, F3.5); a new event format (would
  touch the bridge, the record and the tests for no gain).

A3 WHAT MOVES FROM THE RP2040, AND WHERE IT LIVES. The keymap, Caps Lock
locking, the reset combo, F12's host map, the mouse CPI conversion, the pad
mapping and the Competition Pro descriptor move with their units (F3.3) to a
platform-neutral HAL directory, for example src/hal/usbhid/ (beside
src/hal/am_input_bridge.c), built into the Pi kernel and, while the RP2040
remains, into its firmware from the same files. Placement principle
restated: everything an A500 keyboard MCU owns lives in a "virtual keyboard
MCU" on core 3; the dividing line is still the D4 packet. Moving files is a
repository-structure change (Manifest 6.3): his decision; a pure move is its
own small release (Manifest 6.5) [INF]. Caveat: R-DM-FWHASH says the
firmware build is not reproducible against the last recorded hash
(SIMD_PATHS_MILESTONE_STATE.md:305), so "the RP2040 image is unchanged by
the move" cannot be shown by hash; it is shown by the host tests and the
compiled objects [INF].

A4 CAPS LOCK'S LED. With the lock on the Pi, the worker can send
SET_REPORT(Output, bit 1) when the lock toggles, which the boot keyboard
requires for its LED (HID 1.11 F.3, F1.7) and which the A500 keyboard
showed (ADR-0034:206-214). It is new behaviour (today the LED stays dark),
host-facing only; the guest sees nothing new. His decision (domande Q8).

A5 THE RP2040 PATH. Two sources into one bridge would interleave two SEQ
streams and two keyboard presences: not allowed [INF from the packet
contract]. So exactly one source per image: a build option selecting
uart0 (RP2040) or the virtual wire (USB). Proposed: the RP2040 stays the
default until the acceptance release, then USB becomes the default and the
RP2040 path stays buildable as the rollback for one milestone, then a
release removes it (domande Q5). The UART's TX (the console and the
capture) is unaffected; its RX line, GPIO15, becomes unused.

A6 WHAT THE GUEST SEES: NOTHING NEW, VERIFIED AGAINST ADR-0034's ARGUMENT.
ADR-0034's Context: "the guest sees the CIA-A registers and the SP interrupt
- never the KCLK/KDAT wire", and the event boundary re-quantizes every input
to the line (ADR-0034:52-78). Under A2 the events reaching the port are the
same events in the same order; what changes is the time a host event
arrives (sooner: no 434 us per packet), i.e. at which line boundary it is
applied, which is already wall-clock dependent today [INF]. One visible
difference is possible and is not a fidelity defect: a moving mouse's
counts may group differently per field because they arrive sooner
[INF]. Caps Lock and the reset combo behave as today (the same unit).

A7 DETERMINISM (Manifest 4.4, :727-743). The contract fixes every line's
published state "given the same ... input sequence"; the input sequence is
recorded at the port's boundary ([BI], ADR-0070) and replayed on the host.
Neither the UART nor USB makes arrival times deterministic, and neither has
to; A2 keeps the record, the replay and the board hash where they are. The
USB worker publishes nothing at the barrier and reads no machine state
[INF]. Scanline determinism is untouched.

A8 THE AMENDMENTS THIS WOULD NEED (each Francesco's under Manifest 6.3;
the sweep that found them is ev_repo_sweep.md X2).
- ADR-0034: D1 (a fourth variant, "D: the Pi decodes HID on core 3 and emits
  the same event stream over an in-memory link", with the alternatives
  re-weighed), D2's path text, D3's placement ("on the RP2040" -> "in the
  virtual keyboard MCU"), D4 (the two codebases become two HAL units on two
  cores; the frozen contract still binds them), D5 (the keymap's side), A1
  (the CPI conversion's side). Best as an Amendment A2 of ADR-0034, not a
  new ADR replacing it [INF].
- The packet contract: section 1 (a third link: the in-memory ring), section
  3 ("The RP2040 sends STATUS attached as its first packet" -> the worker
  does). Frozen release copies stay as they are (contract section 6).
- ADR-0068 D4 ("The host-facing half ... is the RP2040 packet decode",
  :279) and A1.D3's kbd_input.c group; the checks that pin kbd_input_poll's
  shape (tests/check_component_observation.sh, check_input_integration.sh,
  check_uart_overrun.sh, ev_repo_sweep.md X4).
- ADR-0079 D1.3 / ADR-0084 row 1 ("core 3 stays idle") and the worker rule
  sets (ADR-0079 D3 W3/W9 forbid MMIO to the Denise worker; ADR-0084 D2 is
  the inverse for the flip worker; a USB worker needs a third set: PCIe and
  xHCI MMIO yes, mailbox no).
- ADR-0084 D3.5 (the mailbox's runtime callers): one init-time caller on
  core 0, the notify, before the mailbox closes (F3.7).
- mmu.c's two-attribute rule (F3.6) and link.ld's layout for a DMA region:
  R0374 has no ADR; the change wants one (an ADR or an amendment of the
  first USB ADR).
- ADR-0086: D1.1 ("The RP2040 also owns the usage-to-host-function table")
  and D2.5's wording ("the RP2040's lock moved").
- ADR-0008: NO amendment needed: the PCIe, xHCI and hub drivers live under
  src/hal/rpi4/, the portable HID units in src/hal/; nothing enters
  src/machine/ [INF].
- ADR-0060 S4 (vendor artifacts, EMMC2 only) and ADR-0073 S5 (Linux "needs
  asking"): extended by the source ruling (F2.3).
- The Manifest: NO amendment needed for the design: 13.5 already lists
  "physical input acquisition" among the possible pipelines
  (Aminds_Development_Manifest_v2.2.md:1572), 17.3's HAL-side
  host-facing halves cover the worker, and the RP2040 is not named in v2.2
  (ev_repo_sweep.md X2: 0 hits). An amendment of 4.3.1's LIST is his
  option, not a need (ADR-0073 S0). Note: 13.2 selected the Pi 4 partly for
  "direct, memory-mapped hardware access to every peripheral Aminds needs
  ... documented in an official, freely available datasheet" (:1501); the
  VL805 behind PCIe is the first peripheral that premise does not cover.
  That is a fact to record, not a clause to change [INF].
- Annex A.4 (non-normative): its "moves entirely off the Pi" reasoning is
  reversed by his decision; an annotation, not a rewrite.
- The Roadmap: a new milestone (v2.3), F5.

A9 ALTERNATIVES CONSIDERED AND NOT PROPOSED.
- The BCM2711's own xHCI on the USB-C socket. Circle documents "two
  independent xHCI USB host controllers": the VL805 on the USB-A sockets and
  "an internal controller, which is connected to the USB-C power socket (USB
  2.0 only)", enabled with otg_mode=1 (include/circle/sysconfig.h:178-189 at
  Step51.1.1) [HYP, spot-checked]; the datasheet's ETH_PCIe table lists a
  USB0_XHCI_0 interrupt (p.88) [PRIMARY] and no registers. It would avoid
  PCIe, the VL805 and the notify, but the socket is the board's power input,
  so every device would need a power-and-data splitter, and the controller is
  no better documented. Not proposed for the reference setup; recorded in
  case the PCIe path fails (U4).
- Linking Circle (his "b" rejected it; section 0).
- The USB stack on core 0 (its margin, F3.5), on core 2 beside the flip
  (ADR-0084's timing and the parked R-CLEAN-CORE2's claim), or interrupt-
  driven through the GIC (G-GIC undelivered; not needed, A1).
- Keeping the RP2040 and moving its link to SPI (the packet contract's
  admitted alternative, section 1): does not drop the Pico, which is what he
  asked.


5. THE RELEASE PLAN, WITH HONEST RISK
-------------------------------------

Gate Model Policy: new architecture (PCIe, a new memory attribute, a core-3
worker, a new HAL driver class) means Opus at Gates 2-3 where marked, per
CONCURRENT_RELEASE_PROTOCOL.md (CLAUDE.md "Model policy in one line").
Every board step is Francesco's alone. "Host" means proven by host tests.

P1 SOURCES, DESIGN, AND THE MOVE (host only; 0 sittings).
   The source ruling (an ADR in ADR-0073's shape); ADR-0034 Amendment A2 and
   the other amendments' drafts (F4 A8); the move of the portable units to
   src/hal/ with the RP2040 build pointed at them; the virtual wire (ring +
   drain) behind an option, proven on the host by feeding recorded frame
   streams through it and comparing the bridge's output to the UART path's.
   Risk: low. Model: Opus at Gate 2 (architecture), Sonnet at Gate 3 (a move
   and a ring).
P2 THE BOARD PROBE (research option, off by default; 1-3 sittings).
   The MMU additions (F3.6 (1)-(3)) under the option; on core 0 at init:
   read the root complex's identity and status before touching it; PERST#
   and link-up; the VL805's vendor and device IDs (1106:3483), its config
   word at 0x50 (the firmware version); the notify (both length forms, F2.4)
   and the delay; the xHCI's capability registers (HCIVERSION, MaxSlots,
   MaxPorts, scratchpad count, AC64, CSZ) and its Supported Protocol
   capabilities (port count, IHI); then ONE command round trip (No-Op
   Command, then Enable Slot) through rings in the new memory, its
   completion event read by polling. Every result printed to the UART.
   Retires U1-U4, U8 and U10 below. Model: Opus at Gates 2-3.
   Risk: HIGH; this is where the U-Boot bring-up stalled.
P3 ENUMERATION ON CORE 3 (research option; 2-4 sittings).
   The worker on core 3; port power, reset and status change; Address
   Device; descriptors; the VL805's internal hub enumerated (hub class
   requests, port power, port reset); devices behind it addressed through
   the TT; configuration; a plug-unplug loop. Output: the device tree
   printed. Host: the enumeration state machine against a scripted
   controller model (tests our reading of the specifications, not the
   hardware). Model: Opus at Gates 2-3. Risk: HIGH (hub and TT, U5;
   VL805 quirks, U6).
P4 THE KEYBOARD, END TO END (option; 2-3 sittings).
   SET_PROTOCOL(boot), SET_IDLE, interrupt IN, the portable units on core
   3, the virtual wire, the menu's F12, Caps Lock's LED if he wants it (A4),
   hot-plug (STATUS detached -> release-all). Board: typing in Workbench
   1.3, the reset combo, F12 and a swap, the Oracle verdict and rule L
   unchanged. Model: Sonnet (the pattern is set by P3), Opus only if Gate 0
   finds new state. Risk: medium.
P5 MOUSE AND JOYSTICK (option; 1-2 sittings).
   The boot mouse (or report protocol with the existing walker); the
   joystick by report descriptor; the Competition Pro on the VL805 (U7);
   DEV_STATUS. Can merge into P4 if P3 went cleanly. Risk: medium (U7).
P6 THE SWITCH AND THE ACCEPTANCE (1-2 sittings).
   USB becomes the default input; the RP2040 path stays buildable (A5);
   the board Oracle on the three titles, rule L on Spooky Town with USB on
   and a keyboard and mouse attached, a board-hash run with typed input
   replayed on the host ([BI] lines), the core-0 probe's drain cost.
   Model: Sonnet. Risk: medium (core 0's margin).

COUNT: 6 releases (P1-P6), 7-14 board sittings. His 5-6 holds as a COUNT,
with two corrections: (1) the probe (P2) should stand alone before
enumeration, because it retires the risks that would otherwise sink P3;
(2) "xHCI and enumeration" is bigger than it looks, because every HID
device sits behind the VL805's internal hub (F1.5), so a hub driver and
split transactions are mandatory, not an extension. Merging P4 and P5 gives
5; a bad probe (a VL805 that will not answer, a TT quirk, a coherence
fault) adds one or two corrective releases: an honest range is 5-8.

What only the board can prove: PCIe link-up, the notify, the DMA mapping and
cache maintenance, the VL805's quirks, the hub's behaviour, every device's
enumeration, the LED, core 0's margin with USB on. What the host proves: the
portable units (already), the virtual wire's equivalence to the UART path,
the enumeration and HID state machines against scripted descriptors and a
controller model, the structural checks (worker rule set, mailbox callers,
the port's single writer).


6. THE RISKIEST UNKNOWNS, AND HOW THE PROBE RETIRES THEM EARLY
-------------------------------------------------------------

U1 THE FIRST DMA ROUND TRIP (the "hang at the first Enable Slot").
   U-Boot's 2020 Raspberry Pi 4 xHCI bring-up timed out on its first
   command; the fix, commit 61293f519ef75b3ead00a083f65811df31692b9d
   (2020-05-25), added a missing cache flush of the scratchpad array: cache
   coherence, not the firmware and not the notify (agent note; the thread
   https://lists.denx.de/pipermail/u-boot/2020-April/405216.html was
   unreachable from here, only its search summary and the commit were seen)
   [HYP, secondary]. Aminds' design must get the memory attribute or the
   maintenance right for the DCBAA, the scratchpad array and pages, both
   rings, the ERST and every context. P2's No-Op then Enable Slot is the
   test: an event with the right completion code proves addressing,
   attributes and the controller's life in one step.
U2 THE VL805'S FIRMWARE. Mandatory notify on a Rev 1.5 (F1.4), a tag the
   official wiki does not list, a request length the sources disagree on.
   What a VL805 without its firmware presents, and whether reading its
   memory BAR then is safe, are [UNKNOWN] (no source consulted says; all
   three implementations send the notify before touching the xHCI). So P2
   reads the VL805's configuration-space identity (safe after link-up,
   F1.2) before the notify, its xHCI capability registers only after it,
   and prints both; it tries the second length form if the controller
   stays silent (CNR never clearing, F1.6).
U3 THE MAILBOX'S OWNER. The notify must happen on core 0 before the flip
   worker takes the mailbox (F3.7); any later VL805 reset needs core 2's
   transport or an ADR-0084 amendment. P2 places the notify in the init
   order; recovery from a controller error by re-initialisation is out of
   scope until then.
U4 NO PRIMARY SOURCE FOR THE PCIe ROOT COMPLEX. One implementation lineage
   (F2.4). Every register fact is confirmed by an observation on the board
   (a read-back, the link bits, the VL805's IDs) before it is built on.
U5 THE INTERNAL HUB AND THE TT. Mandatory (F1.5); USB 2.0 chapter 11 not
   yet read (F1.7); the VLI_HUB_TT_QUIRK depends on a firmware version P2
   reads. P3 enumerates the hub first, alone, before any HID device.
U6 THE OTHER VL805 QUIRKS (TRB_OVERFETCH, EP_CTX_BROKEN_DCS,
   AVOID_DQ_ON_LINK; F1.6). Designed around from the start (double-size ring
   segments, the TRB's cycle bit, no dequeue pointer on a Link TRB): cheap
   to honour, expensive to discover [INF].
U7 THE COMPETITION PRO. It drops off the RP2040's bus on GET_DESCRIPTOR
   (report) (F1.7); on the VL805 it may behave, or may not. The stored
   descriptor (am_pad_quirk) moves with the units; the probe of P3 lists it.
   R-DM-JOY: the joystick has not been tested with the current RP2040
   firmware either (SIMD_PATHS_MILESTONE_STATE.md:312).
U8 THE MMU CHANGES. The PCIe block is mapped cacheable today and the
   outbound window not at all (F3.6); a new memory attribute is the first
   change to mmu.c's two-type rule since R0374. Under an option, with the
   default images byte-identical until the switch (ADR-0086 D8 precedent).
U9 CORE 0's MARGIN. The drain's cost and core 3's memory traffic, measured
   by the core-0 probe and rule L on Spooky Town (P6); a paced poll (A1)
   is the design's answer, the measurement is the proof.
U10 THE STATE THE FIRMWARE LEAVES. Whether the VideoCore bootloader leaves
   PCIe up (it can boot from USB) is [UNKNOWN]; Linux asserts PERST# anyway
   (F1.2). P2 reads the status before touching it and prints it.
U11 INVISIBLE ABORTS. A configuration access before link-up aborts the CPU
   (pcie-brcmstb.c:714-716) and every core runs with PSTATE.A masked
   (F3.5): the abort would be pending and unseen, and the access may read
   garbage or stall. P2 never touches device configuration space before the
   link bits say up; whether to unmask SError during the probe is a P2 Gate
   0 question tied to R-SMP-ASYNC [INF].


7. THE PROTOCOL'S CHECKLISTS, AS APPLIED
----------------------------------------

A-i  Searches of the mechanism names across the repository: VL805, xHCI,
     PCIe, "native USB", "USB stack", "USB host" (ev_repo_sweep.md X1);
     RP2040 across the ADRs, the Manifest, the Roadmap, the annexes,
     include/, src/, tests/, tools/ (X2); the firmware's includes (X3); the
     checks that read the drain (X4). Searches of the external sources: the
     xHCI 1.2c text layer for "Integrated Hub Implemented", interrupter
     enables, "poll", the 64 KB boundary rule, "Max Scratchpad Buffers",
     "Block Set Address Request", "Context Size (CSZ)", "64-bit Addressing
     Capability" (page lists in ev_spec_extracts.md E0); HID 1.11 for
     Set_Protocol, Set_Report, Set_Idle, the boot subclass, Appendix B, LED,
     Caps Lock (E0).
A-ii Dispositions: ev_repo_sweep.md per hit; sources.md per source. On-
     topic sources NOT READ, carried as findings owed before the first
     release's Gate 2: USB 2.0 (chapters 9 and 11); HUT 1.7 (keyboard page
     re-check); the PCI-SIG documents (not obtained); the U-Boot 2020 thread
     (unreachable); Intel's adopter terms. xHCI 1.2c and HID 1.11 were read
     at the pages cited, not cover to cover.
A-iii No completeness claim is made about any external tree: the pinned
     clones were read at the files named in sources.md, not swept.
A-iv The PDFs' page counts against their text layers: xHCI 1.2c 600 pages,
     0 near-empty; HID 1.11 97 pages, 3 near-empty (cover and blank pages);
     HUT 1.7 441 pages, 0 near-empty; BCM2711 rel. 4 searched in its text
     layer only (a figure-only page would be missed: the address-map figure
     on p.5 was read through its labels, which carry the PCIe range) (E0).
A-iv-bis Content sweeps ran with LC_ALL=C /bin/grep -a.
A-v  Every "silent" in this record states what the source does say beside
     it (the wiki's tags, the datasheet's PCIe rows, Circle's VL805 mention).
B-i  Single-source claims and their checks: the hub in the VL805 (vendor
     document; checked against Circle's IHI = 1 on port 1 and xHCI 1.2c
     4.24.2's IHI rule); no dedicated EEPROM on Rev 1.5 (two vendor texts,
     one a script); the polling permission (one primary sentence, in the
     specification's own initialization section, 4.2), checked against an
     implementation that does it on this very controller: U-Boot v2026.10
     runs its xHCI without interrupts, testing the event ring's cycle bit in
     event_ready and looping in xhci_wait_for_event
     (drivers/usb/host/xhci-ring.c:435, :461-470) [HYP, spot-checked]; Circle
     and Linux take the interrupt. U-Boot's polling is synchronous (one
     request at a time); an asynchronous poll of several interrupt-IN
     endpoints on a free core is confirmed only on the board (P3).
B-ii/iii The PCIe lineage counted as one witness (F2.4); the request-length
     dissent stays open for the board.
B-iv No earlier resolution is reopened: ADR-0034 D1's alternatives are
     extended, not re-weighed against their own evidence.


8. WHAT THIS RECORD DOES NOT SETTLE
-----------------------------------

- The VL805 firmware version and the board revision on his board.
- The request length of the notify that works.
- Whether the Competition Pro enumerates on the VL805.
- The drain's cost on core 0 and core 3's effect on rule L.
- The PCI configuration-header layout's primary source.
- The scope of Intel's xHCI adopter terms.
- Whether R-PRES-CORE3 is given up for USB (his decision).
None of these is guessed above; each has a named place where it is read.
