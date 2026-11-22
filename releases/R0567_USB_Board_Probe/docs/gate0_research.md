R0567 - NATIVE USB INPUT, P2: THE BOARD PROBE - GATE 0 RESEARCH RECORD
=======================================================================

Date: 2026-11-23. Branch r0567-gate0, from origin/main 3e8e0856 (R0565 FROZEN and
merged; R0566 FROZEN on its branch r0566-gate0 at 4e878305, not yet merged to
main). Worktree /home/francesco/aminds-build/r0567-gate0-wt.

Model in force: Opus 5.5 (claude-opus-5-5), the session's model. The repository's
.claude/settings.json carries no model key; ~/.claude/settings.json sets
effortLevel "high". The Gate Model Policy puts Gate 0 on Sonnet even in an
escalated release (CONCURRENT_RELEASE_PROTOCOL.md rule 13): this Gate 0 ran on
Opus, a recorded deviation (rule 14; CLAUDE.md, "Model changes are never a reason
to stop"), as R0566's Gate 0 was.

Standing: Gate 0 of a release. No src/ change. Nothing built. Nothing run on the
board. Non-normative: the Manifest, the Roadmap, the ADRs and the active state
file win (Manifest 11.1).

Files of this Gate 0 (all in releases/R0567_USB_Board_Probe/):
  docs/gate0_research.md      this record (deliverables 1, 3, 4)
  docs/gate0/probe_design.md  what the probe does, prints and proves (deliverable 2)
  docs/gate0/sitting_plan.md  the one-boot sitting, in Italian (deliverable 5)
  docs/gate0/domande.md       the question for Francesco, in Italian (deliverable 7)
  docs/gate0/sources_r0567.md every source, its pin and its grade; the sweeps (A-i, A-ii)
  docs/gate0/ev_extracts.txt   short quoted extracts with page or line (E-numbers below)
  R0567_USB_Board_Probe.md    the Release Document draft (deliverable 6)

Tags (ADR-0088's grades, as ratified 2026-11-22):
  [PRIMARY]  xHCI 1.2c, USB 2.0, HID 1.11, HUT 1.7 (ADR-0088 S1); the BCM2711 ARM
             Peripherals rel. 4 and DDI 0487 (Manifest 4.3.1).
  [HYP]      Linux v6.12 adc21867, rpi-6.12.y dcc3a57b, U-Boot v2026.10 55084065,
             Circle Step51.1.1 7a81e1b4 (ADR-0088 S2): only the BCM2711 PCIe
             registers and bring-up, tag 0x00030058, the VL805 quirks; ONE witness
             on PCIe; read at the pin, never copied; every fact confirmed on the board.
  [VENDOR]   Raspberry Pi documentation 97485d97, rpi-eeprom 439fc2e9, the mailbox
             wiki (pinned in this record), Intel 615212-003 for standard PCI header
             field positions only (ADR-0088 S3).
  [S4-HYP]   the PCI configuration header layout: a hypothesis confirmed on the board
             (ADR-0088 S4).
  [REPO]     this repository at 3e8e0856.
  [OBS]      an earlier board observation recorded in this repository.
  [INF]      this record's inference.
  Every fact below is labelled ESTABLISHED (primary, or a board observation
  already on record) or HYPOTHESIS (to confirm on the board at S1).

Discipline (ADR-0088 S2, S7; "decisione b"): the implementation sources are
described here in this record's own words at the level of sequence and register
facts (offset, bit, value), each cited file:line at its pin; no code shape is
reproduced and nothing is copied. Circle is consult-only.


0. WHAT P2 IS, AND WHAT BINDS IT
---------------------------------

Roadmap v2.3 §9B, P2's row: "Under a research option, off by default: the MMU
additions; on core 0 at initialisation, the root complex's status read before it
is touched (U10), PERST# and link-up, the VL805's IDs (1106:3483) and its firmware
version (config word 0x50), the notify (both request lengths, F2.4) and its delay,
the xHCI's capability registers and Supported Protocol capabilities, then one
command round trip (No-Op, then Enable Slot) through rings in the new memory, its
event read by polling; every result printed to the UART." Proved on the board;
retires U1-U4, U8, U10; risk high. Sitting S1: "the probe image, one boot (the
guest's input still the RP2040)"; nothing on the Pi's USB sockets.

Binding decisions (premises, not reopened): his "decisione b"; Q1-Q10 "tutte
raccomandate" (Q7 a core 3 to the USB stack; Q10 a Opus at Gates 2-3 of P1-P3);
Roadmap v2.3 N1-N7 (N2 a: the virtual wire is P4's); R0566's D1 a and D2 a;
ADR-0088 (RATIFIED 2026-11-22) and ADR-0034 A2 (RATIFIED 2026-11-22), read on
branch r0566-gate0 at 4e878305; his standing rule "dobbiamo ridurre al minimo e
all'essenziale i run sulla board"; his newest instruction "ok avvia automaticamente
e non chiedermi conferma". ADR-0034 A2.4 names exactly two companion texts for P2:
"ADR-0084 D3.5 (0084:132), the mailbox's runtime callers | the VL805 notify (tag
0x00030058) | P2" and "the memory map (src/hal/rpi4/mmu.c, R0374; no ADR) | the
PCIe mappings and the controller's DMA memory (the form of the text, a new ADR or
an amendment, is P2's Gate 0's) | P2" (ADR-0034 on r0566-gate0, A2.4 table).


1. RESEARCH RECORD
------------------

1.1 THE PCIe BRING-UP SEQUENCE ON THE BCM2711
............................................

What is primary.
- ESTABLISHED [PRIMARY, BCM2711 rel. 4 §1.2.2, PDF p.5]: in Low Peripheral mode the
  ARM sees "Main peripherals available from 0x0_FC00_0000 to 0x0_FF7F_FFFF"; Figure 1
  places PCIe at 0x6_0000_0000..0x7_FFFF_FFFF in the ARM's view; §1.2.4: "a peripheral
  described in this document as being at legacy address 0x7Enn_nnnn is ... visible to
  the ARM at 0x0_FEnn_nnnn if Low Peripheral mode is enabled" (E10, E11).
- ESTABLISHED [OBS]: the board runs in Low Peripheral mode: every shipped driver
  addresses 0xFE00_0000-based registers and works (the PL011 at 0xFE201000 since
  R0123; src/hal/rpi4/am_sd_rpi4.h:86-87 says so of every driver).
- The datasheet has no PCIe register chapter (research F1.1; E4 of
  docs/research/usb_native/ev_spec_extracts.md). Everything below about the root
  complex's registers is therefore HYPOTHESIS [HYP, one witness].

The register block.
- HYPOTHESIS: the root complex's registers at legacy 0x7D50_0000, 0x9310 bytes long
  (Linux bcm2711.dtsi:555-557, reg <0x0 0x7d500000 0x9310>, through the scb ranges
  at :552, which map 0x7c000000 to 0xfc000000). By the datasheet's own translation
  rule (§1.2.4, applied to 0x7Dnn_nnnn) the ARM address is 0xFD50_0000 [INF from a
  primary rule and a HYP offset]. So the block is 0xFD50_0000..0xFD50_930F.

The sequence, as the lineage does it on this SoC, in this record's words. Offsets
are from 0xFD50_0000. Linux = v6.12 drivers/pci/controller/pcie-brcmstb.c (blob
9321280f); U-Boot = v2026.10 drivers/pci/pcie_brcmstb.c (blob 1b03b0a7); Circle =
lib/bcmpciehostbridge.cpp (blob 49013d91). All HYPOTHESIS.

  S0 Read before touching (U10). RGR1_SW_INIT_1 at 0x9210 (Linux :1661 bcm2711
     uses pcie_offsets; U-Boot :854), PCIE_STATUS 0x4068 (Linux :103), REVISION
     0x406C (:109), HARD_DEBUG 0x4204 (:1664), MISC_CTRL 0x4008 (:58), and the root
     port's own configuration header at offset 0 (bus 0 is "the RC registers",
     reached directly: Linux :711-712; U-Boot :258-261). Reading the RC's own block
     needs no link (only bus >= 1 aborts without link, Linux :714-716) [HYP].
  S1 Assert the bridge reset (RGR1_SW_INIT_1 bit 1, mask 0x2: Linux :155) and
     PERST# (bit 0, mask 0x1: :152; asserted explicitly on BCM2711 because "some
     bootloaders may deassert it", :1043-1050); wait 100-200 us (:1052; U-Boot
     100 us, :615).
  S2 Release the bridge reset (bit 1 = 0); clear SERDES_IDDQ (HARD_DEBUG bit 27,
     mask 0x08000000: Linux :131, :1063); wait 100-200 us (:1066).
  S3 MISC_CTRL: SCB_ACCESS_EN (0x1000), CFG_READ_UR_MODE (0x2000), MAX_BURST_SIZE
     field 0x300000 = 0 meaning 128 bytes on BCM2711 (:1076), RCB_MPS_MODE (0x400),
     RCB_64B_MODE (0x80) (Linux :59-63, :1085-1091); U-Boot sets the same less
     RCB_64B (:641-647). SCB0_SIZE (bits 31:27, mask 0xf8000000) = ilog2(memory
     window size) - 15 (Linux :1107; U-Boot :653-664, "1GB -> 15", :656).
  S4 Inbound windows ("BAR" means inbound window here, Linux :78-83): RC_BAR1
     (0x402C) size 0 = disabled; RC_BAR2 (0x4034 low with size field bits 4:0,
     0x4038 high) = the PCIe offset and the size encoding (size 64 KB..32 GB
     encodes as log2(size) - 15: Linux :305-317); RC_BAR3 (0x403C) size 0 (Linux
     :987-1025 via brcm_bar_reg_offset :971-977; U-Boot :691-697, :494-556).
  S5 Check root-complex mode: PCIE_STATUS bit 7 (0x80) (Linux :104, :686-692,
     :1100-1103; U-Boot after link-up, :729).
  S6 Unadvertise ASPM (PRIV1_LINK_CAPABILITY 0x04DC, bits 11:10 mask 0xc00) as
     U-Boot does (:778-786; Linux instead advertises L1 and L0s, :1133-1139, and in
     start_link programs CLKREQ/L1SS, :1209-1265); show the bridge's class as
     PCI-to-PCI bridge: PRIV1_ID_VAL3 (0x043C) bits 23:0 = 0x060400 (Linux
     :1140-1148; U-Boot :753-754).
  S7 The outbound window 0: WIN0_LO 0x400C / WIN0_HI 0x4010 = the PCIe address;
     BASE_LIMIT 0x4070 = base MB (bits 15:4) and limit MB (bits 31:20); BASE_HI
     0x4080 and LIMIT_HI 0x4084 = the MB values shifted right by 12 (Linux
     :415-457). Linux programs it before PERST# is released (:1151-1179 inside
     setup); U-Boot and Circle after link-up (U-Boot :734-747). A recorded
     intra-lineage difference: the window registers are in the RC's own block and
     need no link, so either order is consistent [INF].
  S8 Inbound endian: VENDOR_SPECIFIC_REG1 (0x0188) bits 3:2 = 0, little endian
     (Linux :41-43, :1181-1186; U-Boot :771-774).
  S9 Release PERST# (bit 0 = 0); wait 100 ms, citing "PCIe CEM specification
     sections 2.2, PCIe r5.0, 6.6.1" (Linux :1280-1288; U-Boot :710-716; the
     PCI-SIG texts were not obtained, ADR-0088 S4); poll PCIE_STATUS for DL_ACTIVE
     (0x20) and PHYLINKUP (0x10) every 5 ms up to another 100 ms (Linux :694-701,
     :1294-1301; U-Boot :721-727).
  S10 After link-up, optionally spread-spectrum clocking through the MDIO port
     (PCIE_RC_DL_MDIO_ADDR/WR/RD 0x1100/0x1104/0x1108; register 0x1f <- 0x1100,
     then SSC_CNTL (0x2) bits 15 and 14 set, wait 1-2 ms, SSC_STATUS (0x1) bits 10
     and 11 = SSC and PLL lock) because the board's device tree asks for it
     ("brcm,enable-ssc", bcm2711.dtsi:586); failure is non-fatal in both (Linux
     :367-401, :1306-1312; U-Boot :376-411, :756-762).
  S11 Read the link status: the RC's PCIe capability at 0x00AC (Linux :38), its
     Link Status half-word at 0xAC + 0x12 (current speed, negotiated width) (Linux
     :1314-1320) [HYP: the capability's internal layout is PCI-SIG's, not obtained].
  S12 Configure the root port as a bridge (bus 0's header, Type 1): primary bus 0,
     secondary 1, subordinate 1 (offsets 0x18-0x1A), memory base and limit (0x20,
     0x22; register bits 15:4 = address bits 31:20), Command (0x04) memory-space and
     bus-master enables (bits 1 and 2) (Circle :705-733; Linux leaves it to its PCI
     core). Field positions: Intel 615212-003 Table 14-1 and PCICMD [VENDOR, ADR-0088
     S3/S4]; hypothesis until the readback.
  S13 Configuration space of bus 1: write (bus << 20 | dev << 15 | fn << 12) to
     EXT_CFG_INDEX (0x9000), then access EXT_CFG_DATA (0x8000) + register offset
     (Linux :703-722 with include/linux/pci-ecam.h:23-34; U-Boot :243-276). "An
     access to our HW w/o link-up will cause a CPU Abort" (Linux :714; U-Boot :265).
     The VL805 is bus 1 device 0 function 0 (Circle xhciconfig.h:31-36; Linux DT
     bcm2711-rpi-4-b.dts:232-245, usb@0,0 under pci@0,0).

Independence (protocol B-ii/B-iii; ADR-0088 S2): Circle's bridge "has been ported
from the Linux driver" (research F1.2); U-Boot carries the same register names
and order. The three are ONE witness. Where they differ (S3's RCB_64B, S6's ASPM
and CLKREQ, S7's order), the difference is recorded and P2 picks one variant
explicitly (probe_design.md §3), each to be confirmed by its readback; no variant
is "settled" by agreement.

What the board must show (the confirmation ADR-0088 S2 requires): every register
written in S1-S8 and S12 read back as written; PCIE_STATUS's three bits after S9;
the VL805's identity through S13.


1.2 THE NOTIFY CALL, AND WHEN IT MUST HAPPEN
...........................................

The tag and its payload (HYPOTHESIS, [HYP], one witness: the U-Boot comment and
the Linux comment are near-identical, so U-Boot is not presumed independent of
Linux on the tag, ADR-0088 S2's N-7 rule [INF from the two texts]):
- tag 0x00030058 NOTIFY_XHCI_RESET (Linux raspberrypi-firmware.h:93; U-Boot
  mach/mbox.h:511; Circle bcmpropertytags.h:48; and this repository's own
  extract releases/R0463_SD_Storage_Path/docs/sources/
  vendor_firmware_tags_and_emmc2_driver.txt:76 [REPO]);
- value: one u32, the device address bus << 20 | slot << 15 | func << 12, i.e.
  0x00100000 for bus 1 device 0 (Linux reset-raspberrypi.c:43-48; U-Boot
  msg.c:229-237; Circle xhcidevice.cpp:146-150);
- request-length word: Linux 0 (drivers/firmware/raspberrypi.c:169-170:
  buf_size = 4, req_resp_size = 0, and the header's own comment, "the length of the
  request (though it doesn't appear to be currently used by the firmware)",
  raspberrypi-firmware.h:24-27); U-Boot 4 (mbox.h:94-98 sets val_len =
  sizeof(body.req) = 4, struct at :513-522); Circle 4 (xhcidevice.cpp:150, the
  fourth argument). The recorded dissent of research F2.4.
- delay after it: Linux 200-1000 us "Wait for vl805 to startup"
  (reset-raspberrypi.c:56-57); U-Boot 200 us (msg.c:246); Circle none.

The weighing of the dissent (protocol B-ii; not a count):
- The vendor's own document on the field's meaning: the mailbox property wiki's
  tag format gives the third word as "Request codes: b31 clear: request; b30-b0:
  reserved" (Mailbox-property-interface.md:36-45, pinned in sources_r0567.md;
  E1) [VENDOR]. A reserved field is written 0 (the convention this repository
  follows for every reserved field it writes, e.g. xHCI's RsvdZ, E20). So the
  wiki supports 0 for the request word, and gives no meaning to 4.
- This repository's practice, board-observed: every property tag the project
  posts writes 0 in that word (src/hal/rpi4/am_fb_rpi4.c:299-347, :1592-1597,
  :1617-1619, and the flip worker's transport) and the firmware answers them
  [OBS: every Kickstart boot since R0436].
- The wiki also says "Unknown tags are ignored (the response bit will not be set)"
  (Mailbox-property-interface.md:5; E2) [VENDOR]: after the call, bit 31 of the
  tag's third word tells whether the firmware RECOGNISED the tag. This is an
  observable the implementations do not check; the probe prints it.
- Resolution for the probe's ORDER: form A = request word 0 first (the vendor
  document's meaning and the project's observed practice; Linux's form), form B =
  4 second (U-Boot's and Circle's form) only if form A leaves the tag
  unrecognised or the controller silent. Which form the firmware wants stays a
  HYPOTHESIS until the board answers (U2).

The official wiki is silent on the tag: it lists the VideoCore, hardware, config,
shared-resource, power, clock, LED, voltage, temperature, memory, execute,
Dispmanx, EDID, frame buffer and cursor tags (Mailbox-property-interface.md
section headings :49-1105; sweep in sources_r0567.md X5) and nothing named xHCI,
VL805 or PCIe; neither does any other page of the wiki (X5) [VENDOR; protocol A-v].

Does this board need it (research F1.4): a Pi 4B of revision 1.3 or earlier has a
dedicated VL805 EEPROM, a later one does not (boot-eeprom.adoc:315-316;
rpi-eeprom-update:743-747) [VENDOR]; his board is revision 1.5 [OBS, his report,
aminds_rpi4_hardware_available]. So the notify is mandatory after every PERST#
[INF from two vendor statements]; HYPOTHESIS until the probe sees the controller
answer only after it.

When, in this repository (ESTABLISHED [REPO]):
- One property transport on core 0: mbox_call in am_fb_rpi4.c (:232-273), its
  buffer g_mbox (:111-112); every message in the image is posted from that file
  (:1560-1562).
- In the shipped (flip-core) image core 0's mailbox closes in fc_start
  (main.c:2193-2240; the flag g_fb_mbox_closed set at :2230), called from
  ks_on_start after ks_storage_load and gov_prime (main.c:2379-2405, the call at
  :2404); after it mbox_call refuses with "WARNING flip-mbox: core 0 call after the
  handover" (am_fb_rpi4.c:234-244); core 2 owns the mailbox from then (ADR-0084
  D3.1-D3.3).
- So the notify is sent by core 0 during initialisation, long before fc_start.
  The probe sends it from kernel_main after mmu_enable and the secondary release
  (main.c:3549-3577: core 0's vectors :3549, mmu_enable :3551, the release :3577), before the machine's first stage (marker 5, :3597) [design,
  probe_design.md §2]. The order is "after link-up and the bridge's
  configuration, before the VL805's memory space is enabled": Circle sends it after
  its bridge initialisation and before enabling the device
  (xhcidevice.cpp:137-156, bcmpciehostbridge.cpp:324-340); Linux after the PCI core
  has enumerated the bus and before usb_hcd_pci_probe enables the device
  (xhci-pci.c:590-609; pci-quirks.c:1263-1273 skips the BIOS handoff on this
  controller) [HYP, one witness; INF for the common point].
- The call needs a new exported function in am_fb_rpi4.c (the one transport), built
  only with the probe option: ONE generic one-word property call (tag, u32 in, the
  request word, the overall code, the tag's response word and the u32 back), used
  by the probe for both "get board revision" (0x00010002) and the notify, so the
  public mailbox API grows by one function, not two. ADR-0084 D3.5's closed-world
  list gains one init-time caller on core 0, before the handover (ADR plan §4).
- D3.5's static check is tests/check_flip_mbox.sh: its row M1 ("the functions of
  am_fb_rpi4.c that reach mbox_call, as a public API, are exactly PROTO P2's
  nine") and row M2 (their callers outside am_fb_rpi4.c, an exact list; "an added
  caller fails") are read in a union view that keeps every conditional not naming
  AM_CORES*/AMINDS_VSYNC_ALIGN (its header, :5-15). A new function and its caller,
  even under #ifdef AM_USB_PROBE, FAIL M1 and M2. The assertion is amended where it
  lives (Gate 3): M1 becomes ten with the probe's function named, M2 gains the
  probe's caller, and a new row requires the probe's call in kernel_main to precede
  the Kickstart stage (hence fc_start) in the views that carry the option.
- Re-sending it at runtime after a controller error is out of scope (R-USB-REINIT).


1.3 THE MEMORY-MAP AND MMU ADDITIONS
...................................

Today (ESTABLISHED [REPO], src/hal/rpi4/mmu.c, R0374, no ADR):
- flat identity map, 39-bit VA, 4 KiB granule (mmu.c:57-60); two MAIR attributes,
  index 0 Device-nGnRnE (0x00), index 1 Normal WB RA/WA (0xFF) (:20-30);
- g_level1[0..2] = 1 GiB Normal blocks (:108-111); g_level1[3] -> g_level2_top,
  2 MiB blocks, Normal below MMU_DEVICE_BASE = 0xFE000000 and Device at and above
  (:113-125; mmu.h:88); every other level-1 entry invalid (:103-106);
- device_block: AttrIndx 0, AP RW EL1, SH 0, AF, NS, PXN, UXN (:90-97);
- the tables are built with the MMU off, cleaned, and never modified after
  mmu_enable; the secondaries join the same TTBR0/MAIR/TCR (ADR-0074 D4,
  g_smp_param; D4.5 walker coherence).

Consequences for the probe [INF from the code and the map of 1.1]:
- The PCIe register block at 0xFD50_0000 lies in level-2 entry 490 (0xFD40_0000
  .. 0xFD5F_FFFF; (0xFD500000 - 0xC0000000) / 2 MiB = 490.5), which is mapped
  NORMAL cacheable today. It must be Device before it is touched.
- The outbound window at CPU 0x6_0000_0000 is in level-1 entry 24 (0x6_0000_0000 /
  1 GiB), INVALID today. It must be a Device block. 24 < 2^(39-30) = 512 and the
  PA fits TCR.IPS 40 bits (mmu.c:55) [arithmetic].
- The proposal for the probe image only (behind the option; the default tables are
  unchanged byte for byte):
    (M1) g_level2_top[490] = device_block(0xFD40_0000), the 2 MiB block holding the
         root complex's 0x9310 bytes;
    (M2) g_level1[24] = device_block(0x6_0000_0000), a 1 GiB Device block covering
         the 64 MB outbound window (one descriptor, no new table).
  Device-nGnRnE is the existing attribute 0: no new MAIR attribute is needed for
  MMIO. The DDI 0487 rule ADR-0074 already quotes (B2.11, "After writing to a
  cacheable Location ... software must clean the Location", ADR-0074 Context 4)
  and the project's MMIO practice (every peripheral Device-nGnRnE) cover it.
- Considered and not proposed: moving MMU_DEVICE_BASE down to 0xFC000000, the
  datasheet's start of the main peripherals in Low Peripheral mode (E11). It is the
  principled boundary, but it changes sixteen descriptors instead of one, and two
  checks hard-code 0xFE000000 as "the peripheral window" (tests/den_worker_scan.py:35,
  tests/flip_worker_scan.py:14, citing mmu.h). Smallest Correct Change (§6.5): one
  block. The pre-existing fact that 0xFC00_0000..0xFDFF_FFFF (32 MB of main
  peripherals) is mapped Normal in every image is recorded as a new register row,
  R-MMU-LOWPERI (release document, Register), not fixed here.

The controller's DMA memory (rings, contexts, the scratchpad):
- No primary source says whether PCIe DMA on the BCM2711 is coherent with the A72's
  caches; the upstream DT node carries no dma-coherent property
  (bcm2711.dtsi:555-586) [HYP]; U-Boot's 2020 first-command hang was a missing
  cache flush (research U1) [HYP, secondary]. Treated as NOT coherent (Roadmap §9B,
  "What the research established").
- Two designs satisfy the Roadmap's "memory that is non-cacheable or explicitly
  maintained":
    (a) cacheable static memory with explicit maintenance at every hand-over:
        dc cvac + dsb sy after the CPU writes a structure and before the doorbell;
        dc civac + dsb sy before every read of a line the controller writes (the
        event ring). No new MAIR attribute, no table change beyond M1-M2; mmu.c's
        "two attribute types, and only two" (mmu.c:20) stays true. Precedents
        [REPO]: the mailbox buffer (am_fb_rpi4.c:114-133, "dc civac" sweep around
        each call), the framebuffer clean (ADR-0052 A1, am_fb_rpi4.c:186-206), the
        secondaries' read protocol (smp_rpi4.c:16-18, "dc civac ... dsb sy, then
        the load"). DDI 0487 B2.11 (ADR-0074 Context 4).
    (b) a third MAIR attribute, Normal Non-cacheable, on a reserved 2 MiB-aligned
        region. RAM on this 1 GB board lies entirely in g_level1[0], one 1 GiB
        block, so (b) needs g_level1[0] split into a level-2 table of 512 x 2 MiB
        blocks with one of them non-cacheable: the mapping of ALL of the machine's
        RAM changes in every USB image (TLB reach from one 1 GiB entry to 2 MiB
        entries for core 0's machine, a rule-L risk), the spin line 0xC0 moves from
        a 1 GiB block to a 2 MiB block (R-SMP-MAPCOUPLE's coupling), and a new
        attribute index enters MAIR. An alias VA with different attributes is
        rejected outright: mismatched-attribute aliases of one PA invite
        speculative allocation through the cacheable alias [INF; DDI 0487's
        mismatched-attribute rules, not extracted here].
  Recommended: (a). This is the one choice the sources and his decisions leave
  open; it is put to him (domande.md D1). Either way the probe's No-Op and Enable
  Slot round trip is the board's test of it (U1).
- Placement under (a): one static, 64 KiB-aligned block in .bss of the probe
  unit, one 4 KiB page per structure (DCBAA, scratchpad array, ERST, command ring,
  event ring, then the scratchpad pages), so no structure crosses a PAGESIZE or
  64 KB boundary (xHCI 1.2c p.403, Table 6-1, E13) and no cache line is shared
  with other data (the F10 lesson of ADR-0084 D2). link.ld is unchanged (.bss is
  NOLOAD; boot.S clears it). The inbound window maps it at PCIe address = CPU
  physical address (identity, RC_BAR2 offset 0), so the addresses written into the
  controller are the CPU's physical addresses [INF; HYP mapping, confirmed by the
  round trip].
- The inbound window's size: Linux's DT gives dma-ranges PCIe 0 -> CPU 0, size
  0xC0000000 (bcm2711.dtsi:584-585), which its driver rounds up to 4 GB
  (:894-910); U-Boot sizes it from the firmware's dma-ranges rounded to a power of
  two (:653-664); a secondary report says the firmware's own DT places RAM at PCIe
  0x4_0000_0000 (research S-FBSD, pointer only). The probe programs what this board
  needs: 1 GB at offset 0 (encoding 30 - 15 = 15 in RC_BAR2's size field and in
  SCB0_SIZE), all 1 GB of RAM inside, no overlap with the outbound PCIe range
  0xF800_0000.. (Linux's own comment allows the overlap, :920-950; the probe does
  not need it) [INF; HYP encoding].

Checks the MMU edit touches (protocol A-i; sweep X6 in sources_r0567.md):
- tests/check_smp_release.sh R8 (:680-704) requires mmu.c, mmu.h, boot.S, link.ld,
  uart0.c and uart0.h to equal R0535's base after reverse-applying R0539's
  declared hunks: an option-gated mmu.c hunk FAILS R8 unless it is declared the
  same way (R0539's tests/host/declared/ patches). The assertion is amended where
  it lives, by a declared hunk (the R0539 precedent), at Gate 3.
- tests/check_smp_release.sh R26 (:1170-1194) parses SCTLR_M/C/I from mmu.c: the
  probe does not touch them.
- Register row R-SMP-MAPCOUPLE (SIMD_PATHS_MILESTONE_STATE.md:117; ADR-0074 D4.5):
  owner "any release that edits mmu.c", trigger "the first later mmu.c edit".
  P2 FIRES it. Its re-check, stated now: the spin line 0xC0 stays in g_level1[0], a
  Normal WB Inner Shareable block (unchanged); g_level1[64] (the fault test's
  0x10_0000_0000) stays invalid (P2 writes entry 24, not 64); VA_BITS stays 39;
  TCR_VALUE's walks are unchanged; the tables are still built before mmu_enable and
  never modified after. The barrier cells and the monitor (ADR-0075 D5.1, O6) stay
  in Normal WB .bss. Under (a) nothing the row protects moves; under (b) the spin
  line's block changes from 1 GiB to 2 MiB (above).
- tests/den_worker_scan.py:35 and tests/flip_worker_scan.py:14 take 0xFE000000 as
  the peripheral window: unaffected by M1-M2 (the workers never form PCIe
  addresses; the scans run on images with the workers; the probe image contains
  both workers and the scans must still pass on it, a Gate 3 row).
- tools/check_rpi4_boot_image.sh bounds .bss (:163-200): the probe's DMA block
  (about 160 KiB, probe_design.md §4) grows .bss in the probe image only; Gate 3
  reads the figure against the bound.


1.4 THE xHCI REGISTERS THE PROBE READS, AND THEIR EXPECTED VALUES
................................................................

Layout and meaning are ESTABLISHED [PRIMARY, xHCI 1.2c]; the VALUES on the VL805
are HYPOTHESIS [HYP, Circle xhciconfig.h and xhcidevice.cpp; research F1.5-F1.6]
unless marked. Base = BAR0's address in the CPU view, 0x6_0000_0000 (the outbound
window's start, mapped to PCIe 0xF800_0000 where BAR0 is programmed) [design].

Access width: "all registers should be accessed with Dword references on reads"
for runtime registers (p.389), "Software should read and write these registers
using only Dword accesses" for doorbells (p.396); 64-bit address registers written
"low Dword-first, high-Dword second" when Qword is not used (p.337, 5.1) (E14-E16).
The probe reads and writes 32 bits only, at 32-bit aligned offsets, everywhere
(capability bytes and half-words are extracted from the dword at 00h) [design;
primary rule; it also avoids depending on the BCM2711 outbound path's sub-word
behaviour, which no source states].

Capability registers (Table 5-9, p.348, E17):
  00h CAPLENGTH (8 bits, the operational base offset) | 02h HCIVERSION (BCD;
      0100h = 1.0.0, p.348-349). EXPECT HCIVERSION = 0x0100 [HYP: Circle
      XHCI_SUPPORTED_VERSION 0x100, xhciconfig.h:49, required at
      xhcidevice.cpp:171-179; ADR-0088 register row "HCIVERSION = 0x100 ... P2"].
      CAPLENGTH: no expectation.
  04h HCSPARAMS1: MaxSlots 7:0, MaxIntrs 18:8, MaxPorts 31:24 (Table 5-10, p.349).
      EXPECT MaxPorts = 5 [HYP: Circle XHCI_CONFIG_MAX_PORTS 5 with "assert
      (XHCI_CONFIG_MAX_PORTS >= nMaxPorts)", xhciconfig.h:51, xhcidevice.cpp:191-195;
      and xhciconfig.h:74-79, USB2 port 1, USB3 ports 2-5]; MaxSlots >= 32 [HYP:
      Circle asserts XHCI_CONFIG_MAX_SLOTS 32 <= MaxSlots, :50, xhcidevice.cpp:186-189].
  08h HCSPARAMS2: IST 3:0, ERST Max 7:4, Max Scratchpad Bufs Hi 25:21, SPR 26, Max
      Scratchpad Bufs Lo 31:27 (Table 5-11, p.350-351). EXPECT scratchpad count > 0
      [HYP: Circle asserts nMaxScratchpadBufs > 0, xhcidevice.cpp:245]; exact count
      UNKNOWN (no source states it).
  0Ch HCSPARAMS3 (exit latencies; printed only).
  10h HCCPARAMS1: AC64 bit 0, BNC 1, CSZ 2, PPC 3, PIND 4, LHRC 5, LTC 6, NSS 7,
      PAE 8, SPC 9, SEC 10, CFC 11, MaxPSASize 15:12, xECP 31:16 (dword offset from
      Base) (Table 5-13, p.352-353). EXPECT CSZ = 0 (32-byte contexts) [HYP: Circle
      XHCI_CONTEXT_SIZE 32 and its assert, xhciconfig.h:52, xhcidevice.cpp:201-205];
      AC64: UNKNOWN (downstream Linux sets a 40-bit DMA mask for the VL805,
      rpi-6.12.y xhci-pci.c:467, a hint that AC64 = 1 [HYP]); PPC: UNKNOWN.
  14h DBOFF (31:2, dword offset), 18h RTSOFF (31:5, 32-byte offset) (p.353-354).
  1Ch HCCPARAMS2: defined from xHCI 1.1; on a 1.0 controller read and printed raw,
      not interpreted (ADR-0088 S1: "a 1.1 or 1.2 feature is used only behind the
      capability bit that announces it").

Operational registers at Base + CAPLENGTH (Table 5-18, p.358):
  00h USBCMD: R/S 0, HCRST 1, INTE 2, HSEE 3 (Table 5-20, p.359-362).
  04h USBSTS: HCH 0 (default 1), HSE 2, EINT 3, PCD 4, CNR 11 (default 1), HCE 12
      (Table 5-21, p.363-365). "Software shall not write any Doorbell or
      Operational register of the xHC, other than the USBSTS register, until CNR =
      '0'" (p.365, E18). EXPECT after the firmware load: CNR clears, HCH = 1, HSE =
      HCE = 0.
  08h PAGESIZE: bit n set = 2^(n+12) bytes supported (p.366). EXPECT bit 0 (4 KiB)
      [HYP: Circle asserts it, xhcidevice.cpp:221-222].
  18h CRCR (RCS 0, CS 1, CA 2, CRR 3, pointer 63:6), 30h DCBAAP (63:6), 38h CONFIG
      (MaxSlotsEn 7:0) (p.367-370).
  400h + 10h*(n-1) PORTSC: CCS 0, PED 1, OCA 3, PR 4, PLS 8:5, PP 9, Port Speed
      13:10 (p.371-376).

Runtime registers at Base + RTSOFF (Table 5-35, Table 5-37, p.389-391): MFINDEX at
00h; interrupter 0 at 20h: IMAN (IP 0, IE 1), IMOD, ERSTSZ (+28h), ERSTBA (+30h),
ERDP (+38h; DESI 2:0, EHB 3, pointer 63:4). Doorbell 0 at Base + DBOFF: DB Target 0
= Command Doorbell (Table 5-43, p.396).

Extended capabilities from Base + (xECP << 2): Capability ID 7:0, Next 15:8 in dwords
(Table 7-1, p.476); IDs 1 USB Legacy Support, 2 Supported Protocol (Table 7-2,
p.476-477). Supported Protocol (Tables 7-6..7-9, p.480-481): Revision Minor 23:16
and Major 31:24 (BCD); Name String (dword 1); Compatible Port Offset 7:0, Count
15:8, Protocol Defined 27:16, PSIC 31:28 (dword 2); Protocol Slot Type 4:0 (dword
3); for USB 2: HSO bit 17, IHI bit 18, HLC bit 19, BLC bit 20 (Table 7-15, p.488).
EXPECT [HYP, Circle xhciconfig.h:74-79]: one USB 2.0 capability, ports 1..1, HSO=1,
IHI=1, HLC=0, PSIC=1; one USB 3.x capability, ports 2..5, PSIC=1. IHI = 1 is the
fact that "the USB 2.0 lines on all four ports are connected to a single USB 2.0
hub within the VL805" (usb-bus-on-raspberry-pi.adoc:34 [VENDOR]) as xHCI 1.2c
§4.24.2.1 states it must show (p.329, research E2) [PRIMARY rule].
Protocol Slot Type: the value to put in Enable Slot's Slot Type field (Table 7-9,
p.481; Table 6-59, p.450); "the Protocol Slot Type value of '0' is ... reserved for
the USB Protocol Device Slot type" (footnote 117, p.481): EXPECT 0 [PRIMARY rule
that 0 means USB; the VL805's value HYPOTHESIS].

VL805 configuration space (Type 0 header; xHCI 1.2c §5.2, Figure 5-1, p.340;
R0566 ev_pci_header.md W1) [PRIMARY layout]:
  00h Vendor/Device. EXPECT 0x3483_1106 (device 0x3483: Linux xhci-pci.c:429,
      rpi-6.12.y xhci-pci.c:43; vendor 0x1106 is PCI_VENDOR_ID_VIA, whose value is
      in include/linux/pci_ids.h, not in the sparse clone: [HYP, not read at the
      pin]; Roadmap P2's "1106:3483").
  08h Class Code 09h-0Bh = 0C0330h (§5.2.2) [PRIMARY: what an xHC "shall"
      implement]; EXPECT it, revision ID in 7:0 printed.
  0Eh Header Type = 00h (Type 0, §5.2.1) [PRIMARY].
  10h/14h BAR0/BAR1: a 64-bit memory BAR (bits 2:1 = 10b; Intel 615212-003 PDF p.96,
      R0566 W2 [VENDOR]). BAR0's size by the standard sizing write (all ones, read
      back, restore) [S4-HYP]: EXPECT <= 64 MB (the outbound window) [INF: Circle's
      bridge window is 1 MB, base = limit, bcmpciehostbridge.cpp:720-721, which
      implies BAR0 <= 1 MB].
  50h the VL805's firmware version word (device-specific space, which §5.2 reserves
      for the vendor) [HYP: rpi-6.12.y xhci-pci.c:257-265 reads it; 0x0138C0 is the
      quirk threshold, :30, :471-472; rpi-eeprom release notes 2023-01-04, research
      F1.4]. Read before and after the notify: EXPECT >= 0x0138C0 after it
      [HYP]; before it, UNKNOWN.
  60h SBRN (EXPECT 0x30, USB 3.0), 61h FLADJ (default 20h) (§5.2.3-5.2.4) [PRIMARY
      layout; values HYP].

The command round trip (ESTABLISHED as the specification's procedure; the VL805's
behaviour HYPOTHESIS): xHCI 1.2c §4.2 (p.68-70, E1 of the research) lists the
initialisation; "Interrupts are optional. The xHC may be managed by polling Event
Rings." (p.69 note 7); the No Op Command TRB (type 23, §6.4.3.1, p.449; Table 6-91,
p.471) "provides a simple means for verifying the operation of the Command Ring
mechanisms"; the Enable Slot Command (type 9, §6.4.3.2, p.449-450); the Command
Completion Event (type 33, Table 6-40..6-42, p.441-442): Completion Code 31:24 of
dword 2, Slot ID 31:24 of dword 3, which "shall be cleared to '0' for No Op ... set
to the ID of the newly allocated Device Slot for the Enable Slot Command" (p.442);
Completion Code 1 = Success, 9 = No Slots Available (Table 6-90, p.466-468); Port
Status Change Event type 34 (p.472). Event ring consumption: CCS starts at 1; a TRB
whose cycle bit equals CCS is valid; software "shall write the ERDP with the address
of this TRB to indicate that it has processed all Events" (p.162-163, E19) and
"shall not write the same value to the ERDP register on two consecutive write
operations" (p.164). ERST entry: base 63:6, size 15:0, 16 to 4096 TRBs (Table
6-94/6-95, p.474). The scratchpad: DCBAA entry 0 points to the Scratchpad Buffer
Array when Max Scratchpad Buffers > 0 (p.405).
EXPECT: No-Op -> one Command Completion Event, code 1, Slot ID 0, Command TRB
Pointer = the No-Op's address; Enable Slot -> one Command Completion Event, code 1,
Slot ID in 1..MaxSlotsEn (= 1), pointer = its address. Port Status Change Events
may precede them (the internal hub on port 1) [INF]; the probe prints and skips them.

VL805 quirks the design honours from the start (research F1.6, U6) [HYP,
rpi-6.12.y xhci-pci.c:464-473]: TRB_OVERFETCH (each ring alone in a zeroed page, so
an over-read reads zeros of our own page); AVOID_DQ_ON_LINK (CRCR and ERDP never
point at a Link TRB; the event ring has none, the command ring's Link TRB is never
reached); EP_CTX_BROKEN_DCS and VLI_HUB_TT_QUIRK are P3's (no endpoint, no hub, at
P2). Mainline v6.12 sets RESET_ON_RESUME and LPM_SUPPORT for 0x3483 only
(xhci-pci.c:417-430) [HYP], irrelevant to a probe with no suspend and no LPM.


1.5 WHAT FAILURE LOOKS LIKE, AND HOW IT IS REPORTED
..................................................

ESTABLISHED [REPO] facts the reporting rests on:
- UART0's transmit is ring-buffered and drained by the machine's loop
  (uart0.c:85-118); a line printed just before a hang may never leave the ring.
  So the probe calls uart0_tx_flush() (uart0.c:215) after every marker line,
  before the access the marker announces.
- A synchronous abort on core 0 is taken whatever PSTATE.A says, through core 0's
  vectors (smp_rpi4_core0_vectors, smp_rpi4.c:416-422, installed before mmu_enable
  in every AMINDS_SMP image, main.c:3548-3551), and printed as
  "[SMP] FATAL core 0 el=1 vec=... esr=... elr=... far=... spsr=... ec=..." then
  flushed (smp_rpi4.c:578-597) and the board halts.
- An asynchronous abort (SError) on core 0 stays pending: every core runs with DAIF
  masked (SPSR 0x3C5, boot.S; research F3.5), and nothing unmasks it. ISR_EL1.A,
  bit 8, "Indicates whether an SError exception is pending" (DDI 0487 M.d D24.2.117,
  PDF page 9416, E21) [PRIMARY]; with HCR_EL2.AMO = 0 it shows the PHYSICAL SError
  (ibid.); core 0's HCR_EL2 is 0 at entry [OBS: R0534 01-probe.log:44, quoted in
  ADR-0075 R-BAR-ISAR] and boot.S ORs in RW alone (boot.S:79-81) [REPO]. So the
  probe reads ISR_EL1 at checkpoints and prints bit 8, WITHOUT unmasking anything:
  R-SMP-ASYNC's trigger ("the first release that unmasks an interrupt on any core")
  does not fire, and research U11's question is answered by reading, not unmasking
  [INF from the primary text].

The failure classes (probe_design.md §6 gives the line for each):
  F1 a hang: no line after the last "[USBP] >" marker; the marker names the access
     (e.g. the first read of the root complex, the notify's reply, a config read).
  F2 a synchronous abort: the "[SMP] FATAL core 0" line right after a marker.
  F3 an asynchronous abort: "isr_a=1" on the next checkpoint line.
  F4 a timeout or a refused value: "[USBP] FAIL <step> <reason> t=<us>"; the probe
     stops its own sequence there (PERST#, the controller and the windows are left
     as they are; nothing in the machine uses them) and returns; the boot goes on
     to Workbench.
  F5 a refuted hypothesis that is not a failure (e.g. HCIVERSION 0x0110, MaxPorts
     4, request form B needed): printed with "hyp=ok" or "hyp=REFUTED" on its line;
     the sequence continues while it is safe.
  The last probe line is "[USBP] RESULT PASS" or "[USBP] RESULT FAIL step=<n>".
  A FAIL triggers no automatic retry beyond the one designed (form B of the
  notify); a corrective release follows (Roadmap §9B, Contingency); R-USB-INTXHCI's
  trigger is "P2's probe fails in a way no corrective release can retire".


2. WHAT THE PROBE PRINTS AND WHAT IT PROVES
-------------------------------------------

In docs/gate0/probe_design.md. Summary:
- ONE boot answers everything the host cannot: the root complex before and after
  reset, link-up and its timing, the bridge and VL805 headers, the notify (form A,
  then B only if needed) with the firmware's own "tag recognised" bit, the firmware
  word before and after it, the controller's capability, operational, port and
  extended-capability registers, a controller reset, the No-Op and Enable Slot round
  trip through cacheable maintained memory, the ports after Run, the stop; every
  value printed, timed and marked against its hypothesis.
- Behind a build option, AMINDS_USB_PROBE, OFF by default: default images stay
  byte-identical (shown at Gate 3/4 with R0566's differential identity tool).
- Core 0, at initialisation, before the machine's first stage. Core 3 stays idle at
  P2 (its worker is P3's: Roadmap v2.3 §9B Core 3; ADR-0079 D1.3 and ADR-0084 row 1
  are amended at P3, not here). Reasons: the Roadmap's P2 row says "on core 0 at
  initialisation"; the notify must be core 0's before the handover (1.2); core 0
  has a named fault path (1.5) and the console; core 3 has neither (R-SMP-ASYNC;
  ADR-0079 D3 forbids UART to workers).
- The probe image is the shipped configuration plus the option; after the probe the
  Kickstart stage runs as always, input from the RP2040 (Roadmap S1). The same boot
  therefore shows that the MMU additions and a halted controller do not disturb the
  machine (U8).


3. DEPENDENCY ANALYSIS AND MODEL DECISION
-----------------------------------------

3.1 Freeze Before Progress. P2 builds on: ADR-0088 and ADR-0034 A2 (RATIFIED
2026-11-22, R0566 FROZEN 2026-11-23 on r0566-gate0 at 4e878305, not yet merged);
main at 3e8e0856 for every file it touches. P2 uses none of R0566's moved units
(no usbhid unit enters a Pi image before P4, N2 a). Gate 3 starts on main AFTER
R0566's merge (rule 4: serialised integration in ID order; R0566 < R0567).

3.2 Declared regions (rule 3; evidence, not narrative). P2 will touch:
  src/hal/rpi4/mmu.c           build_tables: two descriptors, #ifdef AM_USB_PROBE
  src/hal/rpi4/am_fb_rpi4.c,.h one new exported property call, #ifdef AM_USB_PROBE
  src/hal/rpi4/main.c          one call site in kernel_main after the secondary
                               release (around :3540-3562), #ifdef AM_USB_PROBE
  src/hal/rpi4/pcie_rpi4.c,.h  NEW: the root complex (bring-up, windows, config)
  src/hal/rpi4/usb_probe.c,.h  NEW: the probe sequence, the xHCI reads, the rings
  src/hal/rpi4/CMakeLists.txt  the option, its refusals, the two new sources
  tests/check_smp_release.sh   R8: one declared hunk for mmu.c (where it lives)
  tests/check_flip_mbox.sh     M1/M2: the probe's mailbox function and caller, a new
                               row for its order (ADR-0084 D3.5, where it lives)
  tools/check_rpi4_driver_syntax.sh  the two new units (proposed, Gate 1 decides)
  CMakeLists.txt (root)        add_test lines for R0567's host tests (append-only,
                               at its own insertion point)
  releases/R0567_USB_Board_Probe/**, docs/adr/0089-*.md (new), dated notes in
  docs/adr/0084, 0074, 0034, 0088 (ADR plan §4), the state files, CLAUDE.md item 1.

- Against R0566 (FROZEN, merging now): R0566 touched CMakeLists.txt (test paths,
  :2980-3032), firmware/rp2040/CMakeLists.txt, src/hal/usbhid/**, tests/hal/usbhid/**,
  tools/check_rpi4_driver_syntax.sh, tests/check_audio_lazy_structure.sh,
  src/hal/rpi4/am_disk_menu.h (one comment), ADR-0034, ADR-0088, the Gate 0
  protocol, both state files, CLAUDE.md. OVERLAP: tools/check_rpi4_driver_syntax.sh
  (R0566 rewrote its unit list) and the root CMakeLists.txt; NATIVE_USB_INPUT
  state file and CLAUDE.md. Resolution: R0567's Gate 3 is cut from main after
  R0566's merge, so these are edits on top of a frozen base, not concurrent edits.
  This Gate 0 deliberately does NOT edit NATIVE_USB_INPUT_MILESTONE_STATE.md (its P2
  row is adjacent to R0566's edited P1 row and would conflict); the P2 row is
  written when R0566 has merged (Release Document, "Next").
- Against R0561 (Gate 3 done, held, needs a rebase; r0561-gate3): R0561 touches
  src/machine/{am_chipset,am_cia,am_machine,am_memory}.c, include/aminds/
  {am_chipset,am_cia}.h, tests/check_{audio_lazy,cia_lazy,component_observation,
  drive_event_closure,hash_coverage,smp_barrier}*.sh, tests/machine/*, root
  CMakeLists.txt (+29, its test registrations), ADR-0022, CLAUDE.md, SIMD state
  file. No src/hal file. OVERLAP with P2: root CMakeLists.txt (both append test
  registrations: separately declared, non-adjacent insertion points, disjoint by
  rule 3's append-only clause) and CLAUDE.md (one status line each; the second to
  integrate re-applies). R0561 changes am_chipset_t's size (main.c's static
  asserts and mmu.h's size annotations are R0561's to update; P2 asserts nothing
  about machine sizes). Disjoint in every source region.
- Against R0565 (FROZEN, merged): P2's base includes it. No open conflict.
- Concurrency: P2 is a SINGLETON (new architecture, rule 3 bullet 2; rule 12).

3.3 Does P2 add new architecture? YES:
- a new HAL device class in src/hal/rpi4/: the BCM2711's PCIe root complex and an
  xHCI host controller behind it (no existing driver touches PCIe; sweep X1);
- new memory-map regions: the PCIe register block mapped Device and the outbound
  window mapped Device, the first mmu.c change since R0374 (sweep X6);
- a new DMA agent (the VL805 mastering RAM through the inbound window) and the
  policy for its memory (1.3, D1);
- a new mailbox caller on core 0 before the handover (ADR-0084 D3.5).
No new CPU state, no machine change (src/machine/, include/aminds/, reference/
untouched), no interrupt unmasked, no core-3 code. ADR-0008 needs no amendment
(drivers under src/hal/rpi4/; ADR-0034 A2 and research A8 already say so).

3.4 Model decision (rule 10, made once here): Opus at Gates 2, 3 and 4 (his Q10 a
names Gates 2-3 of P1-P3; rule 13 extends an escalated release's Opus to Gate 4, as
R0566 recorded); Gate 2 blind through gate-architecture-review (Opus); Sonnet at
Gates 0, 1 and 5. This Gate 0 ran on Opus 5.5: a recorded deviation (rule 14).
Fable only for a specific Gate 3/4 finding (rule 13 second bullet;
gate-deep-investigation), recorded if it happens.


4. ADR PLAN
-----------

4.1 Which texts, and their form. The repository's precedent (ADR-0088 Form): a new
subject gets a new ADR; widening an existing decision is an amendment or addendum.
mmu.c has no ADR (R0374); the PCIe path has none. So:

(A) NEW: ADR-0089 "Native USB Input: the PCIe path, the probe's memory map and the
    controller's memory" (title to settle at Gate 1). Outline:
    Context: ADR-0034 A2.4's two P2 rows; research F1.2-F1.4, F3.6, F3.7, U1-U4, U8,
      U10, U11; this record §1; R0374's map (no ADR); ADR-0074 D4.5; ADR-0084 D3.
    D1 The HAL units: pcie_rpi4 (root complex) and usb_probe (the probe's sequence)
      under src/hal/rpi4/ (ADR-0008 unchanged); research-option-only at P2; what P3
      may keep (pcie_rpi4) and what is research (usb_probe).
    D2 The build option AMINDS_USB_PROBE / AM_USB_PROBE: OFF by default; needs
      AMINDS_SMP and AMINDS_KICKSTART_ROM; refused with AMINDS_BOARD_HASH,
      AMINDS_FLIP_CAL, AMINDS_CORES_K, AMINDS_CORE0_PROBE, AMINDS_SUBSTRATE_PROBE
      (one research instrument per image; the hash image must not be perturbed);
      default images byte-identical (the ADR-0086 D8 / U8 precedent), proved by the
      differential identity (R0566's build_identity tool).
    D3 The memory map, probe image only: M1 (level-2 entry 490 Device) and M2
      (level-1 entry 24 Device); no new MAIR attribute; the tables still built
      before mmu_enable and never modified; the R-SMP-MAPCOUPLE re-check (1.3);
      check_smp_release.sh R8's declared hunk. Becomes mmu.c's first decision
      record: it also states R0374's existing map as Context (two attributes, the
      0xFE000000 boundary), and records R-MMU-LOWPERI.
    D4 The controller's DMA memory: his D1 answer ((a) recommended: cacheable,
      static, page-per-structure, 64 KiB-aligned, maintained by dc cvac / dc civac
      with dsb sy at each hand-over; identity inbound mapping, 1 GB).
    D5 The root complex's sequence S0-S13 as chosen (probe_design.md §3), every
      register fact [HYP] with its witness and its board readback; the variants not
      chosen recorded (Linux's CLKREQ/L1SS and ASPM, Linux's outbound-first order,
      MSI/INTR2 masking).
    D6 The notify: tag 0x00030058, value 0x00100000, form A (request word 0) then B
      (4), the wiki's response bit, the delay (1 ms), the order "after link-up and
      the bridge, before the device's memory space"; through am_fb_rpi4.c's one
      transport, on core 0, before fc_start.
    D7 The xHCI reads and the round trip: what is read, in which order, the
      polling-only posture (USBCMD.INTE = 0, IMAN.IE = 0, no GIC, nothing
      unmasked), the ring geometry, the VL805 quirks honoured.
    D8 Failure reporting: the flushed markers, core 0's FATAL path, ISR_EL1.A read
      without unmasking (R-SMP-ASYNC does not fire), the FAIL lines, the probe
      returning to the boot.
    D9 The sitting S1 (one boot) and what each line decides (probe_design.md §5).
    D10 What does not change: src/machine/, include/aminds/, reference/, the Oracle,
      the default images, cores 1-3, the RP2040 path, G-GIC (trigger-only).
    Amends / Annotates table (dated notes at ratification, the project's form):
      row 1 ADR-0084 D3.5 (0084:132): AMENDED - the closed-world list of mailbox
        callers gains one init-time caller on core 0 in a probe image: the notify
        (and, in the same image, "get board revision" 0x00010002 beside the existing
        "get firmware revision"), through one new probe-only function of
        am_fb_rpi4.c, from kernel_main before fc_start; D3.5's static check
        (tests/check_flip_mbox.sh M1, M2 and a new order row) is amended where it
        lives. This is the
        "ADR-0084 D3.5" companion text ADR-0034 A2.4 names.
      row 2 ADR-0074 D4.5 (walker coherence; R-SMP-MAPCOUPLE): ANNOTATED - the
        re-check of 1.3; the row stays open for the next mmu.c edit.
      row 3 ADR-0034 A2.4 table, P2's two rows: ANNOTATED - "decided by ADR-0089
        D3-D6 and row 1".
      row 4 ADR-0088 S3 and its Register row "The mailbox wiki's pin": ANNOTATED -
        the pin recorded (4.2).
      row 5 mmu.c / mmu.h header comments: under (a) "two attribute types, and only
        two" stays true; the comment gains a pointer to ADR-0089 (Gate 3, code
        comment only, gated text not needed).
      row 6 ADR-0008: NOT amended (research A8; ADR-0034 A2).
      row 7 ADR-0057 (image layout): NOT amended (no link.ld change under (a)).
    Register: R-MMU-LOWPERI (new); R-SMP-MAPCOUPLE (re-checked, stays open);
      R-USB-REINIT, R-USB-INTXHCI (unchanged); ADR-0088's two board rows
      (HCIVERSION, the header layout) closed by S1's reading.

(B) NO separate ADR-0084 amendment document: ADR-0089's row 1 amends D3.5 in
    place, as ADR-0086 amended ADR-0034 through its own Amends table. If the Gate 2
    reviewer prefers a free-standing "ADR-0084 Amendment A1", the text is the same;
    the choice is the reviewer's to raise, not his.

(C) Not needed at P2: ADR-0079 D1.3 / ADR-0084 row 1 / the third worker rule set
    (P3); the packet contract §1 and §3, ADR-0068 D4 and A1.D3 (P4); ADR-0086 D1.1
    and D2.5 (P4); Annex A.4's annotation (whichever release is first to need it).

Gate order (the protocol's "Gate ordering for new-architecture ADRs"): ADR-0089
written at Gate 1 with the spec, reviewed blind at Gate 2 on Opus, ratified by him
before any code; the independent pass precedes the freeze.

4.2 Owed items pinned now.
- THE MAILBOX WIKI (ADR-0088 S3 "pin owed - PROPOSED: the wiki's git revision,
  recorded at the first release that cites it for a fact built on (P2's Gate 0)"):
  PINNED. Repository https://github.com/raspberrypi/firmware.wiki.git, cloned
  2026-11-23 into /home/francesco/aminds-build/ref-notes-usb/r0567-sources/fw-wiki
  (outside the repository). HEAD at retrieval c9e615a74d377a7e94ac2140336d1352941ef9a2
  (2025-02-14, "Updated Accessing mailboxes (markdown)"). The page
  Mailbox-property-interface.md: last changed by commit
  73641bb3cdd40d918927ebc83f5cf4892ea993b8 (2023-12-07, the "last edited" date the
  research cited), git blob 5b80b6a8099124f364655e7620f3c9d9733f3b89, 1,115 lines,
  sha256 1197d7f52ae2ce6b731bb1ea8e1fce93df4395983629994069e71d498160dd8b. That
  sha256 EQUALS this repository's own copy
  releases/R0440_Display_DMA_Line_Copy/docs/sources/firmware_mailbox_property_interface.md
  (R0440, fetched from raw.githubusercontent.com/wiki/raspberrypi/firmware/
  Mailbox-property-interface.md): the page has not changed since R0440. Cite it as
  "the mailbox wiki at 73641bb3 (blob 5b80b6a8)". Accessing-mailboxes.md, consulted
  for the property channel's address rule: sha256
  bdbd0a5535e67103a82bc5f65c058180aa93672ff26f9e09b30c235d8af629ac at HEAD c9e615a7.
- DDI 0487 M.d for ISR_EL1 (D24.2.117): already pinned by ADR-0073 S5 / R0534
  (sha256 80d589a4...20eee3d5); extract E21 added.
- Nothing else owed falls on P2. The four USB 2.0 package files of ADR-0088 S1 are
  owed before P3's Gate 2 (R-USB-SRC's residual), not P2's.


5. THE MINIMAL SITTING PLAN
---------------------------

In docs/gate0/sitting_plan.md (Italian, the table kernel / nome log / esito da
verificare; one boot: the probe image; each printed line's meaning stated in
advance). No other release's sitting is scheduled now (R0561 held, R0565 and R0566
frozen), so S1 is not batched (Roadmap §9B, "Batched with other work").


6. RELEASE DOCUMENT
-------------------

releases/R0567_USB_Board_Probe/R0567_USB_Board_Probe.md (draft).


7. QUESTIONS FOR FRANCESCO
--------------------------

One: D1, the controller's DMA memory (docs/gate0/domande.md, Italian, with the
recommendation (a)). Everything else is settled by the sources, his decisions or
the repository's precedent, as recorded above.


8. PROTOCOL CHECKLISTS, AS APPLIED
----------------------------------

A-i   Repository sweeps of the mechanism names at 3e8e0856 (sources_r0567.md X1-X7):
      VL805, xHCI, PCIe, 0x00030058/NOTIFY_XHCI, MMU_DEVICE_BASE, 0xFD5../0x7D50..,
      0x6_0000_0000, ISR_EL1, daifclr/msr daif, g_level1/g_level2_top, 0xFC000000,
      plus the mailbox callers. External: the xHCI 1.2c text layer for each register
      named in 1.4 (page list in ev_extracts.txt E0); the wiki for xhci, vl805,
      pcie, 0x0003005 (X5); DDI 0487 by its outline for ISR_EL1.
A-ii  Every hit dispositioned (sources_r0567.md). On-topic and NOT READ: none
      left for P2. Not obtained (stated, not assumed absent): the PCI-SIG texts
      (ADR-0088 S4), include/linux/pci_ids.h at the pin (VIA's vendor ID value).
A-iii No completeness claim about any external tree: files read are listed.
A-iv  xHCI 1.2c: 600 pages, text layer on every page (research E0); figures
      read through their labels where cited (Figures 5-6, 5-9, 5-28, 6-15, 6-22,
      6-23, 6-38, 6-40, 7-1). DDI 0487: two pages extracted by page index from the
      outline (PDF pages 9415-9416). BCM2711 rel. 4: text layer of §1.2 (figure 1 via
      its labels, as R0534 and the research did).
A-iv-bis Content sweeps with LC_ALL=C /bin/grep -a; file lists with grep -l.
A-v   Every "silent" states what the source does say: the wiki's tag list (1.2);
      the datasheet's PCIe rows (1.1); xHCI's "Reserved for Device-Specific" at
      40h-5Ch (1.4).
B-i   Single-source claims checked: the request word 0 (the wiki's tag format AND
      the project's board-observed practice); ISR_EL1.A (DDI 0487 AND HCR_EL2 = 0
      observed at R0534); the block address (Linux DT offset AND the datasheet's
      translation rule).
B-ii  The request-length dissent resolved for ORDER by the vendor document's field
      meaning, not by count; the value itself left to the board.
B-iii The PCIe lineage is one witness; no "N of M"; abstentions (Circle's absent
      delay) not counted.
B-iv  No earlier resolution reopened: research F2.4's dissent is carried, not
      re-decided; ADR-0088's grades used as ratified.
