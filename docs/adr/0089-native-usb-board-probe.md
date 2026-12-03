ADR-0089 - Native USB Input's board probe: the BCM2711 PCIe path, the probe image's memory map, the controller's DMA memory, the VL805 notify
==========================================================================================================================================

Status: RATIFIED by Francesco 2026-11-23, revision 4. His words, as received, in the session's question dialog, to "R0567 (la
  sonda USB): ratifichi ADR-0089 con le scelte della sessione (memoria con cache pulita a mano, finestra di 4 GB, controller
  letto solo con un segno del firmware, spegnimento sicuro, un solo chiamante della mailbox)?": "a: ratifico (D1 a)
  (Recommended)" (releases/R0567_USB_Board_Probe/docs/gate0/risposte.md, Ratification). The text ratified is the one at
  commit 3d080566 (this ADR revision 4, the specification revision 4, the sitting plan and the Release Document); the
  ratification covers the items marked PROPOSED below and the session's choices listed in the bullets that follow, D4 (a)
  among them. Gate 2 ran blind on Opus in three attempts (releases/R0567_USB_Board_Probe/docs/gate2/blind_review_1.md,
  blind_review_2.md, blind_review_3.md; dispositions response_1.md, response_2.md, response_3.md), then the coordinating
  session's mechanical check of attempt 3's fixes (docs/gate2/mechanical_check_3.md): PASSED at 3d080566. Placed here at
  R0567's Gate 3 from releases/R0567_USB_Board_Probe/docs/adr_0089_draft.md, unchanged below this status line (R0566's
  practice for ADR-0088). (Revision 4's status line before the ratification read "PROPOSED, revision 4 (2026-11-23, after
  Gate 2 attempt 3). Not ratified.", followed by the history of the three attempts; that text is in the draft, unchanged.)
  - What is his already, and stands as written (premises, not reopened): "decisione b" (Circle consult-only);
    Q1-Q10 "tutte raccomandate" (2026-11-21), in particular Q7 a (core 3 to the USB stack) and Q10 a (Opus at Gates
    2-3 of P1-P3); Roadmap v2.3 "a: approvo (Recommended)" and N1-N7 "a: tutte raccomandate (Recommended)"
    (2026-11-22), in particular N2 a (the virtual wire is P4's); R0566's "a: D1 a, D2 a (Recommended)"; ADR-0088 and
    ADR-0034 Amendment A2, RATIFIED 2026-11-22 ("a: ratifico (Recommended)"); his standing rule "dobbiamo ridurre al
    minimo e all'essenziale i run sulla board"; his instruction of 2026-11-22, "ok avvia automaticamente e non
    chiedermi conferma".
  - What the session chose under that instruction, FOR HIM TO CONFIRM OR CHANGE WITH THIS RATIFICATION: R0567
    Gate 0's one open question, D1 (where the controller's DMA memory lives), answered (a) by the coordinating session
    (D4 below). He may change it to (b) at ratification; the text of D4 says what then changes.
  - What the session ALSO chose under the same instruction at revision 2, each recorded where it stands and
    ratified with this ADR (he may change any): (i) B-1, the inbound window 4 GiB at PCIe 0 -> CPU 0, the lineage's
    value on this board's device tree (D5.3); (ii) C-3, form B decided from configuration-space evidence before the
    controller's memory is read, and no read of the controller's memory without that evidence (D6.2) - AT REVISION 3
    its witness is narrowed (Gate 2 B-4: the rule rests on H9a, a hypothesis, and H9b, a convention with no source,
    board-checked) and it gains consequence (4) (Gate 2 C-8: a word already at the threshold before any notify
    authorises the read without a proven load); (iii) C-1, the stop-and-disable on every FAIL after the device's bus
    mastering is enabled and at the end, and the structures' readback before they are handed over (D4.3, D8.4) - AT
    REVISION 3 its guard is narrowed (Gate 2 B-3: the MMIO half runs only where xHCI allows the write and the path
    answers; the configuration half, which turns bus mastering off, always runs); (iv) B-2 and N-7, the firmware revision read through the one
    new mailbox function, so the probe's single mailbox caller is usbp_prop, the one name of the binding (D6.3, D6.7).
  - What is the session's proposal, marked PROPOSED below: everything else in D1-D10, the hypothesis register and the
    conventions table.
  > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *Amendment A1 (the section "AMENDMENT A1" at the end of this file) is RATIFIED, after sitting S1
  > FAILED (releases/R0567_USB_Board_Probe/docs/gate4/s1_record.txt) and a blind Gate 2 in three attempts on its drafts
  > (docs/gate4/a1_blind_review_1.md .. _3.md; attempt 3 PASS WITH CONDITIONS, all applied in draft 4). His four answers,
  > as received: D1 "a: ratifico (Recommended)"; D-B1 "a: spegni sempre (Recommended)" (A1.11 option (a), both (a.1)
  > and (a.2)); D2 "a: no (Recommended)" (ADR-0088 S3 not widened); D3 "a: R0567 torna al Gate 1 (Recommended)" (the
  > corrective is R0567 returned to Gate 1, frozen only after sitting S1b). The text ratified is the one at the commit
  > that places it here; the drafts it came from (docs/adr_0089_a1_draft.txt, specs/usb_probe_rev5_delta.txt, draft 4
  > at dd1690fa) stay as the record. The ratified text below this status is annotated in place where A1 changes it.*
Date: 2026-11-23.
Release: R0567 (P2 of Native USB Input, NATIVE_USB_INPUT_MILESTONE_STATE.md). Serves P2; P3 builds on D1, D3, D4, D5
  and D6 by its own text.
Satisfies: Roadmap v2.3 §9B, P2's row (Aminds_Strategic_Roadmap_v2.3.md:398) and "What the research established", the
  memory map (:364); ADR-0034 A2.4's two P2 rows (docs/adr/0034-keyboard-serial-input-and-external-input-offload.md on main 09a66ad7, :1122-1123): "ADR-0084 D3.5 (0084:132),
  the mailbox's runtime callers | the VL805 notify (tag 0x00030058) | P2" and "the memory map (src/hal/rpi4/mmu.c,
  R0374; no ADR) | the PCIe mappings and the controller's DMA memory (the form of the text, a new ADR or an amendment,
  is P2's Gate 0's) | P2".
Amends: ADR-0084 D3.5 (row 1 of the table at the end). Annotates: ADR-0074 D4.5 and its register row R-SMP-MAPCOUPLE;
  ADR-0034 A2.4 (its two P2 rows); ADR-0088 S3 and its Register rows. Not amended: ADR-0008, ADR-0057.
Form: a new decision record (R0567 Gate 0 §4.1). The repository's precedent (ADR-0088 Form): a new subject gets a new
  ADR, the widening of an existing decision an amendment. mmu.c has no ADR (R0374) and the PCIe path has none, so the
  map and the path are a new subject; ADR-0084 D3.5 is amended in place through this ADR's Amends table, as ADR-0086
  amended ADR-0034 through its own (R0567 Gate 0 §4.1 (B)).
Model in force: Opus 5.5 (claude-opus-5-5). .claude/settings.json carries no model key; ~/.claude/settings.json sets
  effortLevel "high". The Gate Model Policy puts Gate 1 on Sonnet even in an escalated release
  (docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rule 13): this Gate 1 ran on Opus, a recorded deviation (rule 14;
  CLAUDE.md, "Model changes are never a reason to stop").
Manifest §6.3: the memory map, a new HAL device class and a new mailbox caller are architecture and HAL boundary; he
  ratifies them.

Citation forms. "R1.n" = R0567's Gate 0 record, releases/R0567_USB_Board_Probe/docs/gate0_research.md §1.n. "E<n>" =
  releases/R0567_USB_Board_Probe/docs/gate0/ev_extracts.txt. "SPEC <n>" = releases/R0567_USB_Board_Probe/specs/
  usb_probe.md §<n>. Source pins are ADR-0088's (S1-S3, S7) and docs/gate0/sources_r0567.md's. Repository line
  numbers are at main 3e8e0856 (R0567's Gate 0 base). Grades: [PRIMARY], [VENDOR], [HYP] (ADR-0088 S2: one witness on
  PCIe; read at the pin, never copied; every fact confirmed on the board before anything is built on it), [S4-HYP]
  (ADR-0088 S4), [REPO], [OBS] (a board observation already on record), [INF] (this text's inference), [CONV] (a
  convention this text declares, Manifest §7.2: a chosen value with its reason, not a fact).


CONTEXT
-------

1. What P2 is (Roadmap v2.3 §9B, P2's row, :398): "Under a research option, off by default: the MMU additions; on core
   0 at initialisation, the root complex's status read before it is touched (U10), PERST# and link-up, the VL805's IDs
   (1106:3483) and its firmware version (config word 0x50), the notify (both request lengths, F2.4) and its delay, the
   xHCI's capability registers and Supported Protocol capabilities, then one command round trip (No-Op, then Enable
   Slot) through rings in the new memory, its event read by polling; every result printed to the UART." Sitting S1
   (:424): "the probe image, one boot (the guest's input still the RP2040)".

2. What is primary and what is not. The BCM2711 ARM Peripherals (rel. 4) gives the address map: in Low Peripheral mode
   "Main peripherals available from 0x0_FC00_0000 to 0x0_FF7F_FFFF" (§1.2.2, E10) and the translation of legacy
   0x7Enn_nnnn to 0x0_FEnn_nnnn (§1.2.4, E11) [PRIMARY]; its Figure 1 places PCIe at 0x6_0000_0000..0x7_FFFF_FFFF in
   the ARM's view (R1.1) [PRIMARY]. It has no PCIe register chapter (research F1.1). The xHCI 1.2c specification is
   primary for the controller's programming model (ADR-0088 S1). The VL805 has no public datasheet; the root complex's
   registers, their bring-up and the notify are known only from the S2 lineage (Linux v6.12 adc21867, U-Boot v2026.10
   55084065, Circle Step51.1.1 7a81e1b4, rpi-6.12.y dcc3a57b), ONE witness (ADR-0088 S2); the PCI configuration header
   is [S4-HYP] (ADR-0088 S4). The mailbox wiki is vendor-secondary, pinned at R0567's Gate 0: "the mailbox wiki at
   73641bb3 (blob 5b80b6a8)", equal by sha256 to R0440's copy (R1 §4.2) [VENDOR].

3. The map today (src/hal/rpi4/mmu.c, R0374, no ADR) [REPO]: flat identity map, 39-bit VA, 4 KiB granule (mmu.c:57-60);
   two MAIR attributes, index 0 Device-nGnRnE (0x00) and index 1 Normal Write-Back RA/WA (0xFF) (:20-30); g_level1[0..2]
   1 GiB Normal blocks (:108-111); g_level1[3] -> g_level2_top, 2 MiB blocks, Normal below MMU_DEVICE_BASE = 0xFE000000
   and Device at and above it (:113-125; mmu.h); every other level-1 entry invalid (:103-106); device_block = AttrIndx 0,
   AP RW EL1, SH 0, AF, NS, PXN, UXN (:90-97); the tables are built before mmu_enable with the MMU off, cleaned, and never
   modified after (:197-219); the secondaries join the same TTBR0/MAIR/TCR (ADR-0074 D4.1-D4.5).

4. Two consequences for P2 [INF from 2 and 3, arithmetic]: the root complex's block at 0xFD50_0000 (R1.1: Linux
   bcm2711.dtsi:555-557, reg <0x0 0x7d500000 0x9310>, through the scb ranges at :552, translated by §1.2.4's rule
   [INF from a primary rule and a HYP offset]) lies in g_level2_top[490] ((0xFD500000 - 0xC0000000) / 2 MiB = 490.5),
   mapped NORMAL cacheable today; the outbound window at CPU 0x6_0000_0000 lies in g_level1[24] (0x6_0000_0000 / 1 GiB),
   INVALID today. 24 < 2^(39-30) = 512 and 0x6_0000_0000 < 2^40 (TCR.IPS = 40 bits, mmu.c:55).

5. The mailbox on core 0 [REPO]: one property transport, mbox_call (am_fb_rpi4.c:232-273), one buffer g_mbox (:111-112);
   every message in the image is posted from that file (:1557-1562, R0463's statement). In the shipped (flip-core)
   image core 0's mailbox closes in fc_start, after which mbox_call refuses with "WARNING flip-mbox: core 0 call after
   the handover" (am_fb_rpi4.c:234-244; ADR-0084 D3.2, D3.3). ADR-0084 D3.5 (0084:132) is the closed-world list of the
   callers; tests/check_flip_mbox.sh M1 and M2 are its check (:14-16, :148-164).

6. DMA coherence is unsourced. No primary source says whether PCIe DMA on the BCM2711 is coherent with the A72's caches;
   the upstream device-tree node carries no dma-coherent property (bcm2711.dtsi:555-586) [HYP]; U-Boot's 2020 hang at the
   first command was a missing cache flush (research U1) [HYP, secondary]. The Roadmap: "the xHCI's rings and contexts in
   memory that is non-cacheable or explicitly maintained" (:364). The repository already hands memory to another
   agent by explicit maintenance: the mailbox buffer (am_fb_rpi4.c:114-133, dc civac around each call), the
   framebuffer clean (ADR-0052 A1; am_fb_rpi4.c:186-206, dc cvac), the secondaries' read protocol (smp_rpi4.c:16-18)
   [REPO, OBS: every board boot since R0436/R0456]; DDI 0487 B2.11, "After writing to a cacheable Location ... software
   must clean the Location" (quoted in ADR-0074 Context 4) [PRIMARY].

7. Faults on core 0 [REPO, PRIMARY]: a synchronous abort is taken through core 0's vectors in every AMINDS_SMP image
   (smp_rpi4_core0_vectors, installed before mmu_enable, main.c:3548-3551) and printed "[SMP] FATAL core 0 el=1 vec=...
   esr=... elr=... far=... spsr=... ec=... halted" then flushed (smp_rpi4.c:578-597). An SError stays pending while DAIF
   is masked (every core, SPSR 0x3C5, boot.S); ISR_EL1.A, bit 8, "Indicates whether an SError exception is pending"
   and, with HCR_EL2.AMO = 0, shows the physical SError (DDI 0487 M.d D24.2.117, E21) [PRIMARY]; core 0's HCR_EL2 is 0 at
   entry [OBS: R0534 01-probe.log:44, quoted in ADR-0075 R-BAR-ISAR] and boot.S ORs in RW alone (boot.S:79-81) [REPO].


DECISIONS
---------

D1 - The HAL units (PROPOSED)

1. Three new files under src/hal/rpi4/ (ADR-0008's confinement: "src/hal/rpi4/ becomes the confined home for all
   Raspberry Pi 4 platform-specific code", ADR-0008 Decision; nothing in src/machine/, include/aminds/, reference/):
   - pcie_rpi4.c, pcie_rpi4.h: the BCM2711 root complex - its register block, the bring-up of D5, the windows, the
     link, configuration access to bus 0 (the root port) and bus 1 (the device). No xHCI knowledge.
   - usb_probe.c, usb_probe.h: the research probe - the sequence of SPEC 6 (the notify of D6, the xHCI reads and the
     round trip of D7, the reporting of D8), its DMA block (D4), its one entry point usb_probe_run(void).
   - usb_probe_hw.h: the ONE seam between the two units above and the hardware: 32-bit MMIO read and write, the
     counter and its frequency (CNTPCT_EL0, CNTFRQ_EL0), the two cache-maintenance forms of D4, the ISR_EL1 read, the
     property call of D6.3 (usbp_prop: ONE name, declared in this header; on the board defined in usb_probe.c, because
     the closed-world check of D6.7 reads calls in .c files; on the host defined by the fake), the console
     (uart0_puts, uart0_tx_flush), the DMA-window test. On the board each other name is a static inline function on
     the real register or call; on the host (SPEC 11, T-SEQ) the same names are bound to a scripted fake controller, so
     the sequence that runs on the board is the sequence the host proves.
   - pcie_rpi4.h also holds the ONE definition of every address of the path (revision 2, Gate 2 C-4; Manifest §16.3,
     §7.2): the root complex's base 0xFD50_0000 and size 0x9310, the outbound window's CPU base 0x6_0000_0000, PCIe
     base 0xF800_0000 and size 64 MB, the inbound window's size 4 GiB. mmu.c's two block addresses, the controller's
     CPU address XB and the window registers' values are derived from them, tied by _Static_assert (SPEC 3, 6.2).
2. Status at P2: all three are built ONLY with the option of D2. P3 may keep pcie_rpi4 by its own ratified text; usb_probe
   is research and P3 decides whether to keep, change or remove it. Nothing here binds P3.
   > [Annotated by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); placed
   > 2026-11-24.] (ADR-0090 D1.2; its Amends row 6) Decided: pcie_rpi4 is kept unchanged and called from usb_boot.c;
   > usb_probe is kept unchanged and not built in a USB-host image. The text above is not removed.
3. ADR-0008 is not amended (research A8; ADR-0034 A2 already says the drivers live under src/hal/rpi4/). The abstract
   HAL interface it defers is still deferred: the seam of item 1 is internal to two research units, not a HAL interface.

D2 - The build option (PROPOSED)

1. AMINDS_USB_PROBE (CMake option, default OFF) defines AM_USB_PROBE=1. Every byte R0567 adds to an image is under
   #ifdef AM_USB_PROBE or inside the three new files, which CMake compiles only when the option is ON.
2. It NEEDS AMINDS_FLIP_CORE=ON and AMINDS_KICKSTART_ROM (the probe image is the shipped configuration plus the option:
   the flip core, the cut, the cores, the disk menu as shipped; the Kickstart stage runs after the probe, its input the
   RP2040 over UART0, so the same boot shows the probe left the machine undisturbed, U8). AMINDS_FLIP_CORE brings
   AMINDS_SMP (core 0's named fault path, Context 7) and AMINDS_SMP_CORES with it (src/hal/rpi4/CMakeLists.txt:714,
   :717; AMINDS_FLIP_CAL, the other way to satisfy :717, is refused with the ROM, :762). It is REFUSED with AMINDS_BOARD_HASH (the hash image is the board's proof that it computes what the host
   computes, and must not be perturbed), AMINDS_CORES_K and AMINDS_CORE0_PROBE (one research instrument per image).
   Every other research option is already refused with AMINDS_FLIP_CORE (CMakeLists.txt:720-747). Each refusal is a
   FATAL_ERROR in the file's form, naming the fix, numbered R0567-1..R0567-5 (SPEC 2).
3. With the option OFF every image is byte-identical to the same image built from R0567's base (kernel8.img and
   aminds_rpi4_boot.elf, cmp), for the F (shipped), H (board-hash) and bootstrap configurations: proved by a
   differential build, R0566's method (SPEC 9). This is the milestone's rule "Default images byte-identical until P6"
   (NATIVE_USB_INPUT_MILESTONE_STATE.md, Standing constraints; U8; the ADR-0086 D8 precedent).
4. The image says which it is: the banner token " usb-probe=on" after " disk-menu=on" and before " disk=" (R0460's rule,
   CMakeLists.txt:431-434).

D3 - The memory map, probe image only (PROPOSED)

1. In build_tables, under #ifdef AM_USB_PROBE, after every existing assignment and before the function returns, two
   descriptors, both with the existing device_block (AttrIndx 0, Device-nGnRnE, PXN, UXN):
     (M1) g_level2_top[490] = device_block(0xFD40_0000): the 2 MiB block 0xFD40_0000..0xFD5F_FFFF, holding the root
          complex's 0x9310 bytes at 0xFD50_0000 [HYP offset, Context 4];
     (M2) g_level1[24] = device_block(0x6_0000_0000): one 1 GiB block 0x6_0000_0000..0x6_3FFF_FFFF, holding the 64 MB
          outbound window of D5 (one descriptor, no new table).
   Nothing else of mmu.c changes: no new MAIR attribute ("two attribute types, and only two", mmu.c:20, stays true),
   TCR_VALUE, VA_BITS (39), SCTLR and the enable sequence unchanged; the tables are still built with the MMU off before
   mmu_enable and never modified after (ADR-0074 D4.5's premise). The secondaries, which join core 0's tables, see the
   two descriptors too; no secondary forms an address in either block (the flip and Denise workers' scans, which check
   every address their code forms, still pass on the probe image: SPEC 10).
2. Device-nGnRnE for both is the existing attribute of every peripheral (mmu.c:113-125; "A UART mapped cacheable does
   not work", mmu.h) [REPO]; Device memory is not accessed speculatively (DDI 0487's Device memory rules, as mmu.c's
   peripheral window already relies on) [PRIMARY, cited as the file's existing premise].
3. Not done, recorded: moving MMU_DEVICE_BASE down to 0xFC000000, the datasheet's start of the main peripherals in Low
   Peripheral mode (E10). It is the principled boundary, but it changes sixteen descriptors in every image, and two
   checks take 0xFE000000 as the peripheral window (tests/den_worker_scan.py:35, tests/flip_worker_scan.py, citing
   mmu.h). Smallest Correct Change (Manifest §6.5): one block in the probe image. The pre-existing fact that
   0xFC00_0000..0xFDFF_FFFF is mapped Normal in every image is recorded as register row R-MMU-LOWPERI, not fixed here.
   > [Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).] (ADR-0090 A6.8; SPEC 18 row 10; his R0577 D4, "a: la lascio registrata com'è (Recommended)") P6 does not move MMU_DEVICE_BASE and does not edit mmu.c: no MMU change; R-MMU-LOWPERI stays registered as recorded. The text above is not removed.
4. R-SMP-MAPCOUPLE re-checked (ADR-0074 D4.5): the spin line 0xC0 stays in g_level1[0], a Normal Write-Back Inner
   Shareable block; g_level1[64] (the fault test's 0x10_0000_0000) stays invalid (M2 writes entry 24); VA_BITS stays 39;
   TCR_VALUE's cacheable Inner Shareable walks are unchanged; the tables are built before mmu_enable and never modified;
   the barrier cells and the monitor (ADR-0075 D5.1, O6) stay in Normal Write-Back .bss. Nothing the row protects moves.
   The row stays open for the next mmu.c edit. The check is mechanical at Gate 3 (SPEC 11, T-MMU).
5. mmu.c becomes the subject of a decision record for the first time: Context 3 states R0374's map as it is; this ADR
   records it, it does not re-decide it.
   > [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); placed 2026-11-24.]
   > (ADR-0090 Amends row 7) The two descriptors of D3.1 are also built in USB-host images: mmu.c's condition is
   > widened to AM_USB_PROBE or AM_CORES_USB; nothing else of mmu.c changes (R-SMP-MAPCOUPLE fires again, re-checked
   > at R0568's Gate 3, spec 10.7). The text above is not removed.

D4 - The controller's DMA memory: CACHEABLE, EXPLICITLY MAINTAINED (option (a)) - THE SESSION'S CHOICE UNDER HIS
     INSTRUCTION, RATIFIED WITH THIS ADR

1. The choice. R0567 Gate 0 put one question to him, D1 (docs/gate0/domande.md): where the memory the VL805 reads and
   writes by itself lives. Under his instruction "ok avvia automaticamente e non chiedermi conferma" the coordinating
   session answered (a), Gate 0's recommendation: normal cacheable memory with explicit cache maintenance at every
   hand-over. It is recorded here as the session's choice; HE MAY CHANGE IT TO (b) AT RATIFICATION (item 6 says what
   then changes). The reasons, Gate 0's:
   - it is the Smallest Correct Change (Manifest §6.5): no new memory type and no table change beyond D3's two
     descriptors, in the probe image only;
   - it leaves the machine's RAM map untouched in every image, the probe image included: g_level1[0] stays one 1 GiB
     Normal block, so core 0's TLB reach for the machine and R-SMP-MAPCOUPLE's spin-line block do not move;
   - it follows a pattern the project already uses on the board (Context 6), and the one boot of S1 tests it directly:
     the No Op and Enable Slot round trip of D7 cannot complete unless the controller reads what the CPU cleaned and the
     CPU reads what the controller wrote.
2. The memory. One static array in usb_probe.c's .bss, 64 KiB-aligned, of 4 KiB pages, one structure per page (SPEC 4):
   the Device Context Base Address Array, the Scratchpad Buffer Array, the Event Ring Segment Table, the command ring,
   the event ring, then the scratchpad pages. Every structure alone in its page, so none crosses a PAGESIZE or 64 KB
   boundary (xHCI 1.2c Table 6-1, p.403-404, E13) [PRIMARY] and no cache line holds anything else (the F10 lesson of
   ADR-0084 D2) [REPO]. link.ld is unchanged (.bss is NOLOAD; boot.S clears it) [REPO].
3. The hand-over rules (the convention; each a primary rule's application):
   - CPU -> controller: the CPU writes the structure, then "dc cvac" over every 64-byte line it wrote, then "dsb sy",
     then the MMIO write that hands it over (the doorbell, or the register that names it). DDI 0487 B2.11 (Context 6).
     Before the first hand-over (DCBAAP), the structures are read back from memory after their clean and invalidate
     (DCBAA[0], the first scratchpad-array entry, ERST[0], the command ring's Link TRB) and compared with what was
     written; a difference is a FAIL "mem readback", and nothing is handed over (revision 2, Gate 2 C-1; the session's
     choice under his instruction).
   - controller -> CPU: before every read of a line the controller may have written (the event ring), "dc civac" over
     that line, then "dsb sy", then the load. The CPU never writes a line the controller writes, so the civac never
     writes stale data over the controller's (the line is clean when it is invalidated) [INF]. An event is accepted
     only when two such reads in a row agree on all sixteen bytes [CONV: guards against reading a TRB the controller is
     still writing; xHCI places the Cycle bit in the TRB's last dword, p.162, but PCIe write ordering within a line is
     not stated by any source we hold].
   - The scratchpad pages are zeroed, cleaned and invalidated once (dc civac) and never touched again by the CPU.
   - The maintenance stride is 64 bytes, the Cortex-A72's line as every existing sweep of the repository takes it
     (am_fb_rpi4.c:128, "64-byte cache line, Cortex-A72") [REPO; OBS: those sweeps work on every board boot]; every
     structure is a whole number of 64-byte lines and 64-byte aligned, so no stride straddles a structure's edge.
4. The addresses. The inbound window maps PCIe address 0 to CPU physical address 0, 4 GiB (D5.3, S2), and the map is
   the identity (Context 3), so the address written into the controller is the structure's own address. The probe
   FAILs before any hand-over if the block does not lie wholly below 0xC000_0000: the device tree's DMA range, 3 GB
   ("The wrapper around the PCIe block has a bug preventing it from accessing beyond the first 3GB of memory",
   bcm2711.dtsi:579-585: the comment :580-582, the range :584-585) [HYP]; on this 1 GB board the kernel's .bss is linked low (link.ld) [CONV: the check makes the
   premise visible].
5. Not coherent is the assumption, not a finding: if S1 shows the round trip completing, (a) is confirmed for the
   probe's structures (U1's first half); a coherent controller would also complete it, and nothing is lost.
6. (b), REJECTED, with its reason: a reserved 2 MiB-aligned region mapped Normal Non-cacheable through a third MAIR
   attribute. On this 1 GB board all RAM lies in g_level1[0], one 1 GiB block, so (b) splits it into a level-2 table of
   512 x 2 MiB blocks with one non-cacheable: the mapping of ALL of the machine's RAM changes in every USB image (core
   0's TLB reach falls from one 1 GiB entry to 2 MiB entries, a rule-L risk on Spooky Town), the spin line 0xC0 moves
   from a 1 GiB to a 2 MiB block (R-SMP-MAPCOUPLE), a new attribute index enters MAIR, and mmu.c's "two attribute types,
   and only two" ends. Its gain - no maintenance - is a convenience the probe does not need. An alias virtual address
   with other attributes over the same RAM is rejected outright (mismatched-attribute aliases invite speculative
   allocation through the cacheable alias [INF; DDI 0487's mismatched-attribute rules, not extracted]). IF HE CHOOSES
   (b): D3 gains the split and the attribute, R-SMP-MAPCOUPLE's spin-line clause is re-checked against a 2 MiB block,
   items 2-4 lose their maintenance rules, S1 gains a rule-L reading on Spooky Town (a second boot), and the spec is
   revised before Gate 2.
7. If a later release finds the maintenance costly on core 3 (P3-P5), (b) stays open to a release of its own.
   > [Annotated by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); placed
   > 2026-11-24.] (ADR-0090 D6.2, H26; its Amends row 8) D4 and D4.3's hand-over rules are carried to core 3 and
   > extended to Output Device Contexts, Input Contexts, transfer rings and IN buffers; D4.4's 0xC000_0000 check is
   > kept for usbh_dma; D4.7's opening for (b) is unchanged. The text above is not removed.

D5 - The root complex's sequence (PROPOSED; every register fact [HYP], ADR-0088 S2)

1. The sequence is SPEC 6's S0-S6 (the root complex part of the probe's fourteen steps): read before touching (U10);
   assert the bridge reset and PERST#, wait; release the bridge reset, clear SERDES_IDDQ, wait; MISC_CTRL; the inbound
   windows (RC_BAR1 off, RC_BAR2 = PCIe 0 -> CPU 0, 4 GiB, RC_BAR3 off) and SCB0_SIZE 17; root-complex mode; ASPM
   unadvertised; the class as PCI-to-PCI bridge; the outbound window 0 (CPU 0x6_0000_0000 -> PCIe 0xF800_0000, 64 MB);
   inbound endian little; release PERST#, wait 100 ms, poll for link-up; spread spectrum (non-fatal); the link status;
   the bridge header (buses 0/1/1, memory window, Command); configuration access to bus 1 through EXT_CFG_INDEX/DATA.
   Offsets, bits and values are SPEC 6's, each cited file:line at the pin.
   > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *"Read before touching (U10)" becomes: SW_INIT_1 ALONE is read before touching (U10, A1.1); the root
   > complex's other registers are read after the bridge's release (S1r, A1.4); no other offset is accessed while
   > SW_INIT_1 bit 1 may be set (A1.2, item 5 below). S1 read seven other offsets first and they read 0 (S1's record 5.1).*
2. Every register written is read back and printed; a readback that differs is that fact REFUTED and named on its line
   (SPEC 7); the sequence continues where it is safe (SPEC 6 says where it stops).
   > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *For the dword at RC + 0x04, "the register written" is its Command half (bits 15:0): S5's check
   > compares (w & 0xFFFF) with (r & 0xFFFF); the Status half is printed, not compared (A1.5).*
3. The variants the lineage leaves, and the one chosen (R1.1, "Independence"; protocol B-ii: chosen explicitly, never
   "settled" by agreement):
   - RCB_64B_MODE: set (Linux :1085-1091), not U-Boot's omission (:641-647) [CONV: the 64-byte read-completion
     boundary is the A72's line; either is consistent; the readback shows which the hardware keeps].
   - ASPM: unadvertised (U-Boot :778-786), not Linux's L1/L0s advertisement and CLKREQ/L1SS programming (:1133-1139,
     :1209-1265) [CONV: a polled probe needs no link power state, and each Linux write is one more unconfirmed fact];
     HARD_DEBUG's CLKREQ bits (mask 0x00200002, Linux :129-135) are NOT written: S1 clears SERDES_IDDQ alone by
     read-modify-write, and the register is printed before and after, so whatever the firmware left there is recorded
     (revision 2, Gate 2 N-1; the wording "left clear" of revision 1 claimed a state the probe does not set).
   - Order: the windows before PERST# is released (Linux :1151-1179), the bridge header after link-up (Circle :705-733)
     [INF: the windows are the root complex's own registers and need no link].
   - MSI/INTR2 masking (U-Boot :698-702): not done; nothing is routed to the ARM (no GIC, DAIF masked, Context 7).
   - The inbound window's size: 4 GiB at PCIe 0 -> CPU 0, SCB0_SIZE 17 (RC_BAR2_LO 0x11, MISC_CTRL 0x88003480) -
     THE SESSION'S CHOICE UNDER HIS INSTRUCTION at revision 2 (Gate 2 B-1). Every witness programs this on this
     board's device tree, so it gives the one boot its best chance: the DT's dma-ranges is PCIe 0 -> CPU 0, 3 GB
     (bcm2711.dtsi:584-585); Linux rounds the sum of the memory-controller sizes up to a power of two (:905-910;
     memc_size from the same range when "brcm,scb-sizes" is absent, :895-903) and sets cpu_addr 0 (:912-916), giving
     4 GiB, and SCB0_SIZE = ilog2(4 GiB) - 15 = 17 (:1106-1110); U-Boot rounds the DMA region to a power of two for
     RC_BAR2 (:541-551, brcm_ibar_round_size at :546) and for SCB0 (:653-664, whose "1GB -> 15" is an example of the formula,
     not this board's value); Circle's range is 4 GiB (include/circle/memorymap64.h:100-103, the RASPPI == 4 branch). The overlap with the
     outbound PCIe range at 0xF800_0000 is the lineage's own: "If a portion of the viewport does not represent system
     memory -- e.g. 3GB of memory requires a 4GB viewport -- we can map the outbound memory in or after 3GB and even
     though the viewport will overlap the outbound memory the controller will know to send outbound memory downstream
     and everything else upstream." (Linux :933-938) [HYP, one witness]. REJECTED, recorded: 1 GiB (encoding 15),
     revision 1's choice, sized to the board's RAM; no witness programs it on this board, and revision 1's citation of
     U-Boot for it did not carry the claim (Gate 2 B-1).
   - MISC_CTRL's order: one read-modify-write with SCB0_SIZE, before the inbound windows - U-Boot's order (:642-665:
     the bits, then SCB0, then the windows), the variant chosen; Linux writes the bits at :1085-1092 and SCB0 after the
     inbound windows, :1105-1116 [CONV: both are the root complex's own registers, written before PERST# is released;
     the readback shows the value either way] (revision 3, Gate 2 attempt 2 N-8).
   - Configuration accesses are 32-bit only, read-modify-write where a field shares a dword (Circle writes bytes and
     half-words, :705-733) [CONV: no source states the sub-word behaviour of the BCM2711's configuration path].
4. Hypothesis-grade throughout: nothing of D5 is "established" until S1's readbacks; SPEC 8's reader marks each.
5. **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *(new item) THE BRIDGE-RESET RULE (A1.2) [CONV]: (i) from the probe's start until a read
   of SW_INIT_1 that follows S1's own release write shows bit 1 = 0, the probe makes no read and no write of any offset of
   RC + 0x0000..0x930F other than 0x9210; (ii) after that read, no write of SW_INIT_1 sets bit 1. Its reason is the
   lineage's order (every access before the release is to SW_INIT_1; A1 Context 4); Linux :1584-1588 carries it for
   HARD_DEBUG only; S1's capture is consistent with it, not a proof. Not claimed: which offsets answer in reset (no source
   read names them; the BCM2711 datasheet is silent): register row R-USBP-RCRESET. S1's release is guarded by its own
   readback (A1.3) [CONV]: bit 1 still 1 -> FAIL S1 "bridge reset", no other root-complex access.*

D6 - The notify (PROPOSED); the amendment of ADR-0084 D3.5

1. The message [HYP, one witness, ADR-0088 S2's N-7 rule]: tag 0x00030058 (Linux raspberrypi-firmware.h:93; U-Boot
   mach/mbox.h:511; Circle bcmpropertytags.h:48; this repository's extract, releases/R0463_SD_Storage_Path/docs/sources/
   vendor_firmware_tags_and_emmc2_driver.txt:76), value buffer 4 bytes, one u32 in = the device address
   bus << 20 | slot << 15 | func << 12 = 0x0010_0000 for bus 1 device 0 function 0 (Linux reset-raspberrypi.c:43-48;
   U-Boot msg.c:229-237; Circle xhcidevice.cpp:146-150).
2. The request word. Form A writes 0 in the tag's third word; form B writes 4 (research F2.4's dissent: Linux 0,
   drivers/firmware/raspberrypi.c:169-170; U-Boot and Circle 4, mbox.h:94-98, xhcidevice.cpp:150). Form A is sent first:
   the wiki gives the word as "Request codes: b31 clear: request; b30-b0: reserved" (E1) [VENDOR] and this repository
   writes 0 there in every tag it posts, answered on every boot [OBS] (am_fb_rpi4.c:1597 and its siblings). Form B is
   sent only if form A leaves the tag unrecognised (bit 31 of the tag's third word clear after the call: "Unknown tags
   are ignored (the response bit will not be set)", E2 [VENDOR]) or leaves NO EVIDENCE IN CONFIGURATION SPACE that the
   firmware loaded. Which form the firmware wants stays [HYP] until the board answers (U2).
   THE DECISION RULE - THE SESSION'S CHOICE UNDER HIS INSTRUCTION at revision 2 (Gate 2 C-3: "choose the option that
   cannot hang the boot"). No source says that a read of the controller's memory space completes while its firmware is
   absent; an abort or a stall there would end the boot at the read, before form B could be tried. So the decision on
   form B, and on reading the controller at all, is taken from configuration space alone, before the first read
   through the outbound window:
     evidence := (id and w50 after the notify both != 0xFFFFFFFF) AND ((w50 after != w50 read in S6, before any
                 notify) OR (w50 after >= 0x000138C0)),
   an all-ones id or w50 after the notify being an unsupported-request answer, never evidence (revision 4, Gate 2
   C-18: revision 3's difference clause let an all-ones word count),
   w50 being the VL805's word at configuration offset 0x50. WHAT CARRIES THE RULE (revision 3, Gate 2 B-4; Manifest
   §6.4), in two parts:
     H9a [HYP]: 0x50 is the VL805's firmware version word - rpi-6.12.y xhci-pci.c:257-265 reads it as the firmware
       version, :30 defines the quirk threshold 0x0138C0 and :471-472 compare the word against it (revision 4, Gate 2
       N-12); the rpi-eeprom release notes name the VL805 firmware versions in that form (research F1.4). That is ALL the witness says: it is read after the driver
       has the controller, and nothing in it says what the word holds before the firmware is loaded.
     H9b [INF/CONV, NO SOURCE]: the word differs before and after the load, or reaches the threshold only once the
       firmware is loaded. This ADR's inference, chosen as the decision's convention; no source carries it, and Gate 0
       itself recorded the pre-notify value as "UNKNOWN" (docs/gate0_research.md:492-493). It is checked on the board:
       L8 (before) against L9 or L10 (after), and against whether the controller then lives.
   After form A: not recognised,
   or no evidence -> form B. After form B: no evidence -> FAIL "no firmware evidence", and the controller's memory is
   never read. Consequences, recorded: (1) form B may be sent when form A had in fact sufficed (if w50 is not the
   loaded firmware's version on this firmware, or does not change); (2) what the sources say about an extra notify:
   NOTHING about its effect. Linux's comment says the call "triggers the aforementioned process", the firmware load
   after a PCI reset (reset-raspberrypi.c:35-41), and says nothing of a second call; U-Boot sends it at most once per
   boot through a done flag (msg.c:220-223) and states no reason; Circle sends it once (xhcidevice.cpp:146-150). A
   second notify is therefore an unsourced action: if the VideoCore never replies to it, the boot stops at the "S7
   notify B" marker (mbox_call has no time-out, D8.4), localised by the log; (3) if w50 gives no evidence on this
   board, S1 ends at S7 with FAIL "no firmware evidence" without reading the controller: the accepted cost is one
   corrective release and its sitting, declared in the sitting plan. That outcome does NOT refute H9b: with pre=0 and
   no change, one boot cannot tell a firmware that did not load (H8) from a word that does not move with the load
   (H9b); the reader prints "H8/H9b NOT SEPARABLE", and H9b is CONFIRMED only with pre=0, a change, and the
   controller then alive (revision 4, Gate 2 C-20); (4) EVIDENCE PRE-EXISTING
   (revision 3, Gate 2 C-8): if w50 already meets the threshold before any notify (printed pre=1 on L8 and L9), the
   rule is met without any change, and the controller's memory is read WITHOUT A PROVEN LOAD - by H9a such a word
   would mean a loaded firmware, but that reading is itself the hypothesis; the reader flags it, and the sitting
   plan lists it among the accepted costs (a hang or an abort at that read stays possible, localised by the "S8 xhci
   alive" marker). So what the rule buys is narrower than "the boot cannot hang": it never reads the controller on
   NO evidence, under H9a and H9b.
3. The transport: through am_fb_rpi4.c's one transport (Context 5), by ONE new function compiled only with the option:
   a generic one-word property call - tag, request word, one u32 in - returning whether the transport ran, the overall
   response code, the tag's third word and the u32 back, whatever the codes say (mbox_post returns only success or
   failure, am_fb_rpi4.c:363-368, which would hide the bit the probe must print). The probe uses it for the notify
   (both forms), for "get board revision" (0x00010002, E3) and for "get firmware revision" (0x00000001, the same
   request-length-0 shape, am_fb_rpi4.c:1569-1570, :1589-1605), always from ONE function of usb_probe.c, usbp_prop
   (revision 2, Gate 2 B-2: the existing am_fb_rpi4_query_firmware_revision is no longer called by the probe, so there
   is one new caller, inside the seam, seen by the host fake). The public mailbox API grows by one function.
   > [Amended by ADR-0090 (R0568), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"); placed 2026-11-24.]
   > (ADR-0090 Amends row 9) am_fb_rpi4_probe_property is compiled with AMINDS_USB_PROBE or AMINDS_USB_HOST (never
   > both: refusal R0568-1). The text above is not removed.
4. When: once per form, on core 0, from usb_probe_run, which kernel_main calls once, after smp_rpi4_release_all() and
   before marker 5 (main.c:3577, :3597), i.e. before am_machine_init and long before the Kickstart stage's fc_start
   closes core 0's mailbox (main.c:2193-2240, the flag at :2230). Within the probe: after link-up and the bridge's
   configuration, before the VL805's memory space is enabled (Circle sends it after its bridge initialisation and
   before enabling the device, xhcidevice.cpp:137-156; Linux before usb_hcd_pci_probe enables it, xhci-pci.c:590-609)
   [HYP, one witness; INF for the common point]. BAR0 is programmed AFTER the notify (Circle's order: its EnableDevice,
   which places the BAR, follows the notify, xhcidevice.cpp:146-152). The variant not chosen, recorded (Gate 2 N-4):
   in Linux the PCI core assigns the BARs at enumeration, before the driver's probe sends the notify, so there the BAR
   is in place when the firmware loads [INF from the Linux driver structure; HYP].
   > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *"Before the VL805's memory space is enabled" did not hold on the board: the notify's handler sets
   > Memory Space and Bus Master (S1's L8 cmd 0x00100000, L9 0x00100146; the change [OBS], its author [INF]). Under
   > A1.11 (a), his choice, S8 writes the Command register 0 (read back, cmd0 on L11) before it sizes BAR0/BAR1, so the
   > BAR is sized with memory decode and bus master off (A1.11 (a.2)).*
   After each notify the root complex's window and bridge registers are read again and compared with their S2/S5
   values before any outbound access, and the link is watched through the delay (Gate 2 C-2; SPEC 6, S7).
5. The delay after it: 1 ms [CONV: above Linux's 200-1000 us, reset-raspberrypi.c:57-58, and U-Boot's 200 us,
   msg.c:246; Circle waits none]; then the controller is polled for readiness (D7), so the delay is a floor, not the
   wait.
6. Does this board need it: a Pi 4B of revision 1.3 or earlier has a dedicated VL805 EEPROM, a later one does not
   (boot-eeprom.adoc:315-316; rpi-eeprom-update:743-747) [VENDOR]; his board is revision 1.5 [OBS, his report]; so the
   notify is needed after every PERST# [INF], [HYP] until the probe sees the controller answer only after it.
7. ADR-0084 D3.5 AMENDED (Amends row 1): its closed-world list of callers gains, in a probe image only, one init-time
   caller on core 0 before the handover - usb_probe.c's property step, reached from kernel_main through usb_probe_run -
   through the one new function of item 3, from the one caller usbp_prop. D3.5's static check is amended where it
   lives (tests/check_flip_mbox.sh, SPEC 10.3): M1's list of nine becomes ten with am_fb_rpi4_probe_property named;
   M2's caller list gains usbp_prop; M3's BOOT set gains usbp_prop (revision 2, Gate 2 B-2: M3's views resolve only
   AM_CORES* and AMINDS_VSYNC_ALIGN, check_flip_mbox.sh:46-51, :165-178, so without it usbp_prop reads as a run-phase
   caller and M3 fails); a new row M9 holds the order and the confinement; the self-test gains a mutant in which a
   run-phase function calls usbp_prop (M9 must fail it). This is the "ADR-0084 D3.5" companion text ADR-0034 A2.4 names
   for P2.
   Re-sending the notify at runtime after a controller error stays out of scope (R-USB-REINIT, U3).

D7 - The xHCI reads and the round trip (PROPOSED)

1. Layout and meaning are xHCI 1.2c's [PRIMARY]; the VL805's VALUES are [HYP] (Circle xhciconfig.h, xhcidevice.cpp;
   rpi-6.12.y xhci-pci.c; research F1.5-F1.6) and are printed, not assumed (SPEC 7, SPEC 8's hypothesis table).
2. The posture: polling only. "Interrupts are optional. The xHC may be managed by polling Event Rings." (xHCI 1.2c §4.2,
   p.69 note 7) [PRIMARY]. USBCMD.INTE = 0, IMAN.IE = 0, no GIC, nothing unmasked on any core (G-GIC stays
   trigger-only; R-SMP-ASYNC's trigger, "the first release that unmasks an interrupt on any core", does not fire).
3. Access width: 32-bit reads and writes only, at 32-bit aligned offsets, everywhere; 64-bit address registers written
   low dword first, high second (xHCI 1.2c p.337, 389, 396, E14-E16) [PRIMARY]; capability bytes and half-words
   extracted from the dword at 00h [CONV: it also avoids the outbound path's sub-word behaviour, which no source states].
4. The order (SPEC 6, S8-S13): BAR0 sized and placed at PCIe 0xF800_0000 (CPU 0x6_0000_0000), memory space and bus
   master enabled; the capability registers; USBSTS.CNR polled until 0 ("Software shall not write any Doorbell or
   Operational register of the xHC, other than the USBSTS register, until CNR = '0'", p.365, E18); the capability,
   operational, extended-capability and port registers dumped; a controller reset (HCRST; no Operational or Runtime
   write while it is 1, p.360, E18); the structures of D4 written and handed over; the primary interrupter's registers
   initialised before Run (p.391, E24); Run; one No Op Command (type 23; "a simple means for verifying the operation of
   the Command Ring mechanisms", §6.4.3.1, p.449); one Enable Slot Command (type 9, Slot Type = the USB 2 Supported
   Protocol capability's Protocol Slot Type, Table 6-59 p.450, Table 7-9 p.481); each Command Completion Event (type 33)
   read by polling the event ring (§4.9.4, p.162-164, E19); the ports after Run; Stop (R/S = 0, HCH = 1).
5. The geometry [CONV, each inside xHCI's bounds]: MaxSlotsEn = 1; one command ring segment of 16 TRBs whose last is a
   Link TRB back to the first (Toggle Cycle 1, Table 6-86 p.464) that the probe never reaches; one event ring segment
   of 64 TRBs (an ERST entry may name 16 to 4096, Table 6-95 p.474); a scratchpad reserve of 128 pages, the count read
   from HCSPARAMS2 and refused above the reserve (no source states the VL805's count; a refusal there would cost the
   round trip, so the reserve is generous; 512 KiB in the probe image's .bss only).
6. The VL805 quirks honoured from the start [HYP, rpi-6.12.y xhci-pci.c:464-473]: TRB_OVERFETCH (each ring alone in its
   zeroed page, so an over-read reads zeros of our page); AVOID_DQ_ON_LINK (CRCR and ERDP never point at a Link TRB:
   the event ring has none and the command ring's is never reached). EP_CTX_BROKEN_DCS and VLI_HUB_TT_QUIRK are P3's (no
   endpoint, no hub at P2).
7. What the probe does not do: no device enumeration, no port power or reset write (ports are read only), no BIOS/OS
   handoff write in USB Legacy Support (printed only), no interrupter enable, no MSI, no core-3 code.

D8 - Failure reporting (PROPOSED)

1. Every step prints a marker line "[USBP] > <step>" and calls uart0_tx_flush() BEFORE its first risky access, so the
   last line of a hang names the access (uart0's transmit is ring-buffered, drained by the machine's loop,
   uart0.c:85-118; uart0_tx_flush empties the ring, uart0.c:213-222; the PL011's own FIFO drains by itself [INF]).
   > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *... and in S0 and in S1r a marker precedes EACH register read, so a stall names the register (A1.1,
   > A1.4).*
2. A synchronous abort: core 0's existing FATAL path (Context 7); far= names the address; the board halts.
3. An asynchronous abort: ISR_EL1 read (mrs, no unmask) at the checkpoints of SPEC 7; bit 8 printed as isr_a=<0|1>; a 1
   makes the RESULT FAIL ("serror after step n") even if every step passed. THE BASELINE RULE (revision 3, Gate 2
   C-13, carried from SPEC 6 S13 and section 8): the first checkpoint is L0, at the start of S0, before the probe
   touches anything; if L0 reads 1, an SError was pending before the probe, a later 1 cannot be attributed to it, and
   the SError criterion is UNREADABLE for that boot: the RESULT does not use it and prints isr_base=1, and the reader
   records the row as UNREADABLE outside the verdict. Only with L0 = 0 does a later 1 make the RESULT FAIL. Nothing is unmasked, so R-SMP-ASYNC does
   not fire; research U11 is answered by reading.
   > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *The checkpoints gain L1, L2, L3, L3r and L4 (A1.7). A checkpoint reading 1 shows that an SError was
   > PENDING BY it (asynchronous, no bound on its delivery; every segment also holds UART writes), so the cause lies in
   > the accesses before it, not necessarily in the segment just before it. ISR_EL1.A stays 1 once an SError is pending,
   > so a boot shows its FIRST SError only; the reader's SE row names the line ("pending by L<k>").*
4. A timeout or a refused value: "[USBP] FAIL S<n> <reason> t_us=<waited>"; the probe stops its sequence there and
   returns; the boot goes on to Workbench. STOP AND DISABLE (revision 2, Gate 2 C-1; the session's choice under his
   instruction): on every FAIL after S8's write of the VL805's Command register (memory space and bus master on), and
   at the end of S13 whatever the result, the probe runs two halves and prints "[USBP] disable ...":
     - the MMIO half, USBCMD.R/S = 0 and a bounded wait (100 ms) for HCH = 1, ONLY IF, evaluated in this order with
       no later access once one fails (revision 4, Gate 2 C-17): the link is up; caplen passed S8's validity test;
       USBSTS, READ NOW, is not 0xFFFFFFFF and has CNR = 0 (a present reading, since S10's HCRST can re-assert CNR;
       revision 4, Gate 2 C-16); and USBCMD, read now, is neither 0xFFFFFFFF nor with HCRST (bit 1) set; otherwise it
       is skipped and the line names the first clause that failed. An all-ones USBSTS is "unreadable", never HCH = 1. THIS GUARD
       NARROWS revision 2's ("if the operational base is known") - Gate 2 attempt 2 B-3, recorded beside the choice:
       xHCI forbids every Operational write while CNR = 1 ("Software shall not write any Doorbell or Operational
       register of the xHC, other than the USBSTS register, until CNR = '0'", p.365, E18) and while HCRST = 1 (p.360,
       E18), so a FAIL with CNR or HCRST stuck must not write USBCMD;
     - the configuration half, the VL805's Command register written 0 through configuration space (memory space and
       bus master off) with the link checked first, ALWAYS once S8 has written it: a configuration write is not an
       Operational write, so the rules above do not bar it, and it is what takes the device off the bus.
   The reason for both: the inbound window covers all of RAM, and a
   controller left running could, if the maintenance of D4 were refuted, fetch from a zeroed pointer (physical address
   0) and write through it. Before S8 the device cannot master the bus (its bus-master bit is still the reset value
   read in S6) and PERST#, the windows and the bridge are left as they are; nothing in the machine uses them. Every wait is bounded (SPEC 6); the one unbounded wait is mbox_call's own (no time-out,
   ADR-0084 D3.8's last row): a VideoCore that never answers shows as a hang at the notify's marker.
   > **[Amendment A1 to ADR-0089 (R0567), RATIFIED by Francesco 2026-11-23 ("a: ratifico (Recommended)"; A1.11 (a) by "a: spegni sempre (Recommended)"; releases/R0567_USB_Board_Probe/docs/gate4/risposte.txt).]** *(i) "On every FAIL after S8's write of the VL805's Command register" becomes "on every FAIL after the
   > first notify was sent" (A1.11 (a.1)): the flag is set immediately before the first usbp_prop call of tag
   > 0x00030058 (form A), after the "> S7 notify A" marker; the configuration half runs with the link checked first; the
   > MMIO half keeps its guard and its order (before S8's validity test it is skipped with why=caplen, or why=link with
   > the link down). (ii) "Before S8 the device cannot master the bus (its bus-master bit is still the reset value read
   > in S6)" was REFUTED by S1: after the notify the firmware's handler sets Memory Space and Bus Master (C2 L9
   > 0x00100146, A1.11), so DISABLE's configuration half runs from the notify on.*
   > [Annotated by ADR-0090 (R0568) and its Amendment A1, RATIFIED by Francesco 2026-11-23 and 2026-11-24 ("a:
   > ratifico (Recommended)", both); placed 2026-11-24.] (ADR-0090 D13.6-D13.7, A1.1, A1.2; its Amends row 9a as A1
   > restates it) D8.4 as amended by A1.11 (a.1) and (a.2) is carried to the USB-host image by ADR-0090 A1.1 and A1.2:
   > the MMIO half on core 3 under the same guard; the configuration half on core 0 on DEAD, on start = 2 after the
   > notify (the notify-sent flag set before the first usb0_prop call), on a latched core-3 fault or a stalled poll
   > counter, pending while the link is down; the device's Command register written 0 before BAR0 is sized. The text
   > above is not removed.
5. The probe never retries beyond the one designed retry (form B). The last probe line is "[USBP] RESULT PASS" or
   "[USBP] RESULT FAIL step=S<n> reason=<...>", then "[USBP] end".
6. The probe prints raw values and its own control-flow verdicts only; every HYPOTHESIS judgement (confirmed, refuted,
   not reached) is made on the host by the sitting's reader (SPEC 8), from a table fixed before the sitting. The image
   carries no expectation taken from an S2 source except those that steer its control flow (SPEC 6 names each).

D9 - The sitting S1 (PROPOSED)

ONE boot of the probe image (docs/gate1/sitting_plan.md): the shipped configuration plus the option, Workbench 1.3 in
the drive, the keyboard, mouse and joystick on the RP2040 as today, nothing in the Pi's USB-A sockets. Francesco
watches two things: Workbench reaches the desktop; the pointer moves. The capture r0567_s1_usbprobe.log is read by the
reader of SPEC 8, which prints PASS or FAIL for each line with its meaning fixed in SPEC 7 before the sitting. A FAIL is
the probe's answer, not a failed release document: the release records it and a corrective release follows (Roadmap
v2.3 §9B, Contingency, :429); R-USB-INTXHCI's trigger is "P2's probe fails in a way no corrective release can retire".

D10 - What does not change

src/machine/, include/aminds/, reference/, the Oracle, the Frozen Reference; every default image (D2.3); cores 1-3 (core
3 stays in its idle loop: its worker, ADR-0079 D1.3 and ADR-0084 row 1 are P3's); the RP2040 path and firmware; the
UART0 input source; G-GIC (trigger-only); the shipped image (kernel8-r0565-shipped.img stays the delivery); the
Manifest and the Roadmap.


HYPOTHESIS REGISTER (every hypothesis-grade fact this ADR builds on, and its board check; the line names are SPEC 7's)
-------------------------------------------------------------------------------------------------------------------

| id | fact | witness (all one lineage on PCIe) | board check |
| H1 | the RC block at 0xFD50_0000, 0x9310 bytes | Linux bcm2711.dtsi:552-557 | L2 printed at all (no hang, no FATAL). **[A1 (R0567), RATIFIED 2026-11-23:]** L2 printed (SW_INIT_1 answered) and L3r printed (the block answered after the release); REFUTED at a hang or FATAL at an S0/S1r marker, the register named (A1.4; S1's all-zero L2 read CONFIRMED under the old check, s1_record.txt D-4) |
| H2 | register offsets and bits of S1-S6 (SPEC 6) | Linux pcie-brcmstb.c (file:line per register in SPEC 6); U-Boot pcie_brcmstb.c | L3, L4: each readback |
| H3 | PERST# is SW_INIT_1 bit 0, the bridge reset bit 1 | Linux :152, :155 | L3 readback; L5 link only after release |
| H4 | link-up = STATUS bits 5 and 4; RC mode bit 7 | Linux :104-106, :694-701 | L5 |
| H5 | configuration access to bus 1 through EXT_CFG_INDEX 0x9000 / EXT_CFG_DATA 0x8000 | Linux :149-150, :703-722 | L8 id read |
| H6 | the VL805 is 1:0.0, IDs 1106:3483 | Linux xhci-pci.c:429; rpi-6.12.y :43; Circle xhciconfig.h:31-36 | L8 |
| H7 | the PCI header layout (Type 1 root port, Type 0 device) | ADR-0088 S4 witnesses | L7, L8 (ADR-0088's register row). **[A1 (R0567), RATIFIED 2026-11-23:]** L7's comparison is the Command half (A1.5) |
| H8 | tag 0x00030058, value 0x0010_0000, form A or B | D6.1-D6.2 | L9, L10, L11 |
| H9a | config word 0x50 is the VL805's firmware version word [HYP]; STEERS CONTROL FLOW with H9b (D6.2) | rpi-6.12.y xhci-pci.c:257-265, :30, :471-472; rpi-eeprom release notes (research F1.4) | L8, L9, L10, with L11 |
| H9b | the word differs before and after the load, or reaches the threshold only once loaded [INF/CONV: no source; Gate 0 recorded "before it, UNKNOWN", gate0_research.md:492-493] | none: this ADR's convention (D6.2) | board-checked: L8 against L9/L10 (pre=, evidence=) |
| H10 | HCIVERSION 0x0100 | Circle xhciconfig.h:49, xhcidevice.cpp:171-179 | L11 (ADR-0088's register row) |
| H11 | MaxPorts 5, MaxSlots >= 32, CSZ 0, scratchpad count > 0, PAGESIZE bit 0 | Circle xhciconfig.h:50-52, xhcidevice.cpp:186-245 | L12, L13 |
| H12 | Supported Protocol: USB 2.0 port 1 IHI=1 HSO=1; USB 3.x ports 2-5; slot type 0 | Circle xhciconfig.h:74-79; usb-bus-on-raspberry-pi.adoc:34 [VENDOR] | L14 |
| H13 | PCIe DMA reaches RAM through RC_BAR2 at PCIe 0 -> CPU 0, 4 GiB, overlapping the outbound range | DT bcm2711.dtsi:584-585; Linux :895-916, :933-938, :1106-1110; U-Boot :494-556 (rounding :546), :653-664; Circle memorymap64.h:100-103 | L20 |
| H14 | the probe's maintenance (D4) suffices | Context 6 (not a source fact: the design) | L20, L21 |
| H15 | the internal hub connects on port 1 at high speed after Run | [INF] from H12 | L19, L22 |
| H15 **[A1 (R0567), RATIFIED 2026-11-23:]** (replaces the row above; S1 showed it wrong, s1_record.txt D-3) | after Run, without a port reset, port 1 reports the connection of the internal hub: CCS 1, PED 0, PR 0, PLS 7, PP 1; and a Port Status Change Event for port 1; the speed field is not judged (A1.6) | xHCI 1.2c p.371 (HCRST resets PORTSC; footnote 81), p.372, p.373, p.380 Table 5-28 footnote 99, p.376, §4.19.2 p.292 [PRIMARY rule]; the VL805's behaviour and the event [HYP]; usb-bus-on-raspberry-pi.adoc:34 [VENDOR] | L19, L22 (high speed is read only after a port reset, P3's) |
| H18 **[A1 (R0567), RATIFIED 2026-11-23:]** (new) | the bridge reset and PERST# are asserted at handover after an SD-card boot (SW_INIT_1 bits 1:0 = 11) | [OBS] S1's capture C2, L2 (0x00000003) | L2; never steers control flow (A1.1) |
| H16 | the board revision code decodes to 4B, 1 GB, revision 5 | revision-codes.adoc:135-371 (the bit layout) [VENDOR]; his report | L1 |
| H17 | link speed and width (Link Status at RC cap 0xAC + 0x12) | Linux :38, :1316-1318; U-Boot :764-766; the field masks are in pci_regs.h, not read at the pin | L6: INFO or NOT-REACHED only, never CONFIRMED or REFUTED (Gate 2 N-9) |

Recorded with H16: the vendor's table of revision codes (revision-codes.adoc:540-602 at 97485d97) lists no 1 GB Pi 4B
code after revision 1.1 (a03111); a 1 GB revision 1.5 board's code is therefore not in the table, and L1 is decoded by
the field layout, not by table lookup [VENDOR, read 2026-11-23; local copy sha256 ff6b9ac0...a079644].


CONVENTIONS DECLARED (Manifest §7.2: chosen values, each with its reason)
------------------------------------------------------------------------

| value | where | reason |
| 200 us after asserting and after releasing the bridge reset | S1 | the top of Linux's usleep_range(100, 200) (:1052, :1066), above U-Boot's 100 us (:615, :625) |
| 100 ms after PERST# release, then 1 ms polls up to 1,000 ms more | S3 | Linux's and U-Boot's 100 ms ("PCIe CEM ... 2.2, PCIe r5.0, 6.6.1", Linux :1280-1288, U-Boot :710-716; the PCI-SIG text not obtained, ADR-0088 S4); the lineage stops at 100 ms more, the probe looks ten times longer and prints when, so a slow link is a finding, not a FAIL |
| MDIO: 100 us per transaction; SSC failure non-fatal | S4 | the lineage's own bound and posture (Linux :367-401, :1306-1312; U-Boot :376-411, :756-762) |
| device ID: 1 ms polls, up to 1,000 ms | S6 | none stated by any source; a device that answers all-ones for a second after link-up is a finding |
| 1 ms after each notify, with STATUS polled every 10 us through it (link drops printed with t_us), and up to 100 ms more if the link is down at its end | S7 | D6.5; Gate 2 C-2 (b) |
| the firmware-evidence rule on w50 | S7 | D6.2 |
| CNR: 1 ms polls, up to 2,000 ms | S8 | none stated for the VL805's firmware load; 2 s bounds S1's worst case |
| HCRST: 1 ms polls, up to 1,000 ms | S10 | xHCI states no bound; 1 s |
| Run, each command, Stop: 100 ms each; event polls every 10 us | S11-S13 | Stop's 16 ms is xHCI's ("The xHC shall halt within 16 ms. after software clears the Run/Stop bit", p.359; again p.362) [PRIMARY]; 100 ms covers it six times |
| ports after Run: 100 ms of event polling | S13 | to let a connection on port 1 report; no source |
| outbound window 64 MB, CPU 0x6_0000_0000 -> PCIe 0xF800_0000 | S2 | the upstream DT's window (bcm2711.dtsi:577-578) [HYP] |
| inbound 4 GiB at PCIe 0 -> CPU 0; SCB0_SIZE 17 | S2 | D5.3 (the lineage's value on this board) |
| the DMA block below 0xC000_0000 | S0 | D4.4 (the DT's 3 GB DMA range) |
| stop-and-disable: R/S = 0, HCH = 1 within 100 ms, then Command = 0 | after S8, S13 | D8.4 |
| BAR0 refused above 64 MB | S8 | the outbound window's size |
| rings 16 and 64 TRBs; MaxSlotsEn 1; scratchpad reserve 128 pages | S11 | D7.5 |
| an event accepted after two equal reads | S12 | D4.3 |
| 32-bit accesses only | all | D5.3, D7.3 |
| ISR_EL1 checkpoints at the start of S0 (L0, the baseline, D8.3), after S3, S6, S7, S11, and in the RESULT line | SPEC 7 | one per phase, so a pending SError is localised to a phase (Gate 2 attempt 2 N-7: L0 is at the start of S0, not after it) |
| **[A1 (R0567), RATIFIED 2026-11-23:]** ISR_EL1 checkpoints: L0 (the baseline); L1, L2, L3, L3r, L4 (A1.7); after S3, S6, S7, S11; the RESULT line | SPEC 7 | A1.7: a 1 shows an SError pending BY that line; the first SError only |
| **[A1 (R0567), RATIFIED 2026-11-23:]** S1r's order: REVISION, STATUS, HARD_DEBUG, MISC_CTRL, then the three header dwords RC+0x00/0x08/0x0C last | S1r | A1.4: the header dwords are the least-witnessed reads before link-up |
| **[A1 (R0567), RATIFIED 2026-11-23:]** the reads' own durations (L2's t_us, L3r's summed t_us), the second timestamp after a DSB SY (usbp_hw_now_sync) | S0, S1r | A1.8: a slow read that returns is measured on the line, not inferred from his watch |
| **[A1 (R0567), RATIFIED 2026-11-23:]** a marker before EACH read of S0 and S1r | S0, S1r | A1.1, A1.4: a stall names its register |
| **[A1 (R0567), RATIFIED 2026-11-23:]** S1's release tested by its own readback before HARD_DEBUG is touched | S1 | A1.3: a stuck bit 1 must not let another offset be touched in reset |
| **[A1 (R0567), RATIFIED 2026-11-23:]** DISABLE from the first notify on; the Command register written 0 before BAR sizing | S7, S8 | A1.11 (a): the handler, not the probe, enabled the device behind a window over all of RAM |
| S8's validity test before any USBSTS read: caplen >= 0x20, caplen % 4 == 0, hciver not 0x0000/0xFFFF | S8 | Gate 2 C-9: an all-ones dword gives caplen 0xFF, and XB + 0xFF + 4 is an unaligned access to Device memory, which by DDI 0487 M.d B2.8.2 MAY be an Alignment fault: always if the location cannot support unaligned accesses, IMPLEMENTATION DEFINED otherwise (R0535's extract, releases/R0535_Secondary_Release/docs/sources/ddi0487_md_b2_8_alignment_device.txt:5-11); which case applies to the outbound window is not stated by any source read: a possible FATAL where a FAIL is designed (revision 4, Gate 2 B-5) |


ALTERNATIVES CONSIDERED
-----------------------

- The probe on core 3 (the worker's future core). Rejected for P2: the Roadmap's P2 row says "on core 0 at
  initialisation"; the notify must be core 0's before the handover (D6.4); core 0 has a named fault path and the
  console; core 3 has neither (R-SMP-ASYNC; ADR-0079 D3 forbids UART to workers).
- Two sittings (bring-up, then the round trip). Rejected by his standing rule: one boot goes as far as the hardware lets
  it and keeps going after a refuted hypothesis where safe.
- The notify in form B first. Rejected: D6.2 (the vendor's field meaning and the project's observed practice favour 0).
- (b) for the DMA memory: D4.6.
- Moving MMU_DEVICE_BASE: D3.3.
- A free-standing "ADR-0084 Amendment A1" document. Not chosen: this ADR's row 1 amends D3.5 in place (R0567 Gate 0
  §4.1 (B)); the Gate 2 reviewer may prefer the separate form, and the text would be the same.


CONSEQUENCES
------------

- P3 has a ratified PCIe path, map and DMA policy to build on, each hypothesis marked confirmed or refuted by S1.
- Easier: one boot answers U1-U4, U8, U10 and U11 (SPEC 8's retire table); the host proves every branch before it.
- Harder: every S2 fact stays a hypothesis until the board answers; a FAIL costs a corrective release and a sitting
  (the Roadmap's contingency).
- The probe image carries a 532 KiB DMA block and two Device descriptors; no default image changes.


AMENDS / ANNOTATES (dated notes applied at ratification, in the project's form, "> **[Amended by ADR-0089 (R0567),
RATIFIED by Francesco <date> ("<his words>").]** ..." or "[Annotated by ...]"; each row checked against the text it
cites at main 3e8e0856, and for ADR-0034 and ADR-0088 at main 09a66ad7, R0566's freeze merged)
---------------------------------------------------------------------------------------------------------------------

| # | text | kind | change |
| 1 | ADR-0084 D3.5 (docs/adr/0084-flip-core.md:132), "the callers of the public mailbox API outside am_fb_rpi4.c are kernel_main, ks_storage_load (before the handover), print_health and print_pmu_reading ..." | AMENDMENT | in an image built with AMINDS_USB_PROBE the list gains one init-time caller on core 0 before the handover: usb_probe.c's property step (tags 0x00030058, 0x00010002 and 0x00000001: the notify, the board revision and the firmware revision; Gate 2 C-13), reached only from kernel_main through usb_probe_run, after smp_rpi4_release_all and before marker 5, through the one new function of D6.3, called only from usbp_prop; the static check (tests/check_flip_mbox.sh) is amended where it lives: M1 ten functions, M2 gains usbp_prop, M3's BOOT gains usbp_prop, new row M9, a self-test mutant with a run-phase caller of usbp_prop (SPEC 10.3) |
| 2 | ADR-0074 D4.5 (docs/adr/0074-secondary-core-release.md:109) and its register row R-SMP-MAPCOUPLE (:269; SIMD_PATHS_MILESTONE_STATE.md:117) | annotation | the first mmu.c edit since R0374 FIRES the row; re-checked (D3.4): nothing it protects moves; the row stays OPEN for the next mmu.c edit |
| 3 | ADR-0034 A2.4, its two P2 rows (docs/adr/0034-keyboard-serial-input-and-external-input-offload.md:1122-1123) | annotation | "decided by ADR-0089: the notify by D6 and Amends row 1; the memory map by D3, the DMA memory by D4" |
| 4 | ADR-0088 S3, the mailbox wiki's row (docs/adr/0088-native-usb-input-sources.md:77), and its Register rows "The mailbox wiki's pin" (:149), "HCIVERSION = 0x100 on the board's VL805" (:150), "The PCI header layout on the board" (:151) | annotation | the pin recorded: "the mailbox wiki at 73641bb3 (blob 5b80b6a8), sha256 1197d7f5...60dd8b, equal to R0440's copy" (R0567 Gate 0 §4.2), the row DISCHARGED; the two board rows owned by S1 (L11; L7 and L8), closed by S1's reading whatever the values |
| 5 | src/hal/rpi4/mmu.c (R0374's file comment, :1-15) | code comment (Gate 3), inside the new #ifdef block only | the block's comment points to ADR-0089 D3; mmu.h is not edited; "two attribute types, and only two" (:20) stays true |
| 6 | ADR-0008 | not amended | D1.3 |
| 7 | ADR-0057 (the image layout) | not amended | no link.ld change (D4.2) |
| - | Manifest, Roadmap | not edited | |


REGISTER
--------

| row | class | owner | trigger |
| R-MMU-LOWPERI (new) | 0xFC00_0000..0xFDFF_FFFF, main peripherals in Low Peripheral mode (BCM2711 §1.2.2, E10), is mapped Normal cacheable in every image (mmu.c:113-125, MMU_DEVICE_BASE 0xFE000000); no driver uses it today; the probe maps one 2 MiB block of it Device, in the probe image only | P6 (the default switch) or the first release that uses another peripheral below 0xFE000000 | that release's Gate 0 |
| R-SMP-MAPCOUPLE | FIRES at R0567, re-checked (D3.4), stays OPEN | any release that edits mmu.c | the next mmu.c edit |
| ADR-0088's "HCIVERSION = 0x100" and "the PCI header layout on the board" | hypothesis -> observation | S1 | S1's reading (L7, L8, L11) |
| H1-H17 above | hypothesis -> observation | S1 | S1's reading (SPEC 8) |
| **[A1 (R0567), RATIFIED 2026-11-23:]** H1-H18 above (H15 as corrected, H18 new) | hypothesis -> observation | S1b | S1b's reading (SPEC 8, revision 5) |
| R-USBP-RCRESET (new, A1, RATIFIED 2026-11-23) | A1.2's rule rests on the lineage's order and on S1's association, not on a source that names which root-complex offsets answer with the bridge in reset (the BCM2711 datasheet is silent, A1 Context 5); I-H1 is not confirmed and S1b does not test it (A1.10). P3's driver inherits the rule | P3 | P3's Gate 0, or a source found later that states the BCM2711's behaviour in reset |
| R-USBP-FWEVID (new, revision 2; widened at revision 3) | the probe reads the controller's memory only with configuration-space evidence of its firmware (D6.2, H9a and H9b); if w50 gives none on this board, S1 ends at S7 without reading the controller; if w50 meets the threshold before any notify (pre=1), the read is made without a proven load (D6.2 (4)) | P2's corrective release, if any | S1 shows FAIL S7 "no firmware evidence", or pre=1 |
| R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET | unchanged | as recorded | as recorded |
> [Annotated by ADR-0090 (R0568) and its Amendment A1, RATIFIED by Francesco 2026-11-23 and 2026-11-24 ("a: ratifico
> (Recommended)", both); placed 2026-11-24.] (ADR-0090 A1.7 I-1) R-USBP-RCRESET is inherited by R0568's B1:
> usb_boot_run accesses no root-complex offset other than 0x9210 until a SW_INIT_1 read after S1's release write shows
> bit 1 = 0 (R0568 spec 6.1 B1-B4, revision 5). The row stays open; owner P3.
> [Annotated by ADR-0090 A6 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).] (ADR-0090 A6.8; SPEC 18 row 10; his R0577 D4 a) R-MMU-LOWPERI: P6 (R0577) uses no peripheral below 0xFE000000 and does not edit mmu.c; the row stays registered (his D4 a), its owner now the first release that uses another peripheral below 0xFE000000. The table is not changed.


QUESTIONS FOR FRANCESCO (in docs/gate1/ratifica.md, in Italian)
----------------------------------------------------------------

1. Ratify ADR-0089 as written, D1-D10. Recommended: yes.
2. D4, the DMA memory: (a), the session's choice under his instruction, stands unless he changes it to (b).
   Recommended: (a).


REVISION LOG
------------

- Amendment A1 (2026-11-23, RATIFIED the same day, his "a: ratifico (Recommended)" and "a: spegni sempre
  (Recommended)"): A1.1-A1.12 after sitting S1 FAILED (releases/R0567_USB_Board_Probe/docs/gate4/s1_record.txt); A1.11
  option (a), both parts; placed at R0567's reopened Gate 1 (his D3 a), with the dated notes above. Drafts 1-4 and their
  blind Gate 2 attempts 1-3 in docs/adr_0089_a1_draft.txt and docs/gate4/.

- Revision 4 (2026-11-23, after Gate 2 attempt 3, BLOCKED on B-5 only; docs/gate2/blind_review_3.md, dispositions in
  docs/gate2/response_3.md): B-5 the alignment sentence reworded "may ... IMPLEMENTATION DEFINED ... not stated"
  (conventions row; spec S8); C-16, C-17 DISABLE's guard reads USBSTS now and is evaluated in order (D8.4); C-18 an
  all-ones id or w50 after the notify is not evidence (D6.2); C-20 D6.2 (3) reworded, H9b NOT SEPARABLE; N-12 the
  threshold's citation split (:30 defines, :471-472 compare). C-19 in the sitting plan; C-21, N-9..N-11, N-13 in the
  spec. No design change.

- Revision 3 (2026-11-23, after Gate 2 attempt 2, BLOCKED on B-3 and B-4; docs/gate2/blind_review_2.md, dispositions in
  docs/gate2/response_2.md): B-3 DISABLE's guard narrowed into two halves (D8.4; noted beside choice (iii) in the
  status); B-4 H9 split into H9a [HYP] and H9b [INF/CONV, board-checked] and D6.2 reworded (noted beside choice (ii));
  C-8 consequence (4), evidence pre-existing (D6.2, R-USBP-FWEVID); C-9 S8's validity test before the USBSTS read
  (conventions); C-13 Amends row 1 names the three tags and D8.3 carries the L0 baseline rule; N-5 :57-58; N-7 L0 at
  the start of S0; N-8 the MISC_CTRL order (D5.3). C-7, C-10, C-11, C-12, C-14, N-1..N-4, N-6 and §10.5b's refinements
  are in the spec, the sitting plan and the Release Document; C-15 in his sheet.

- Revision 2 (2026-11-23, after Gate 2 attempt 1, BLOCKED; docs/gate2/blind_review_1.md, dispositions in
  docs/gate2/response_1.md): B-1 the inbound window 4 GiB (D5.3, D4.4, H13, conventions), the session's choice; B-2 the
  firmware revision through the new function, usbp_prop the one caller, M3's BOOT (D6.3, D6.7, Amends row 1); C-1
  stop-and-disable and the structures' readback (D8.4, D4.3), the session's choice; C-2 the post-notify re-read and the
  link watch (D6.4); C-3 the firmware-evidence rule (D6.2, H9, R-USBP-FWEVID), the session's choice; C-4 one definition
  per address (D1.1); C-5, C-6 in the spec and the sitting plan; N-1 CLKREQ not written (D5.3); N-4 the BAR-at-notify
  variant (D6.4); N-7 one name, usbp_prop (D1.1); N-9 H17 INFO only; N-2, N-3, N-5, N-6, N-8 in the spec.

- Revision 1 (2026-11-23, R0567 Gate 1): drafted from R0567 Gate 0's outline (docs/gate0_research.md §4.1 (A)) with
  D1 (a) as the session's choice (D4); Gate 1's changes to Gate 0's design: the probe image also needs AMINDS_FLIP_CORE
  (D2.2, so the sat image is the shipped configuration and every refusal of the flip core applies); the scratchpad
  reserve 128 pages, not 32 (D7.5); the hypothesis judgements moved from the image to the host reader (D8.6); the
  two-read event acceptance and the DMA-window check (D4.3, D4.4); the probe's steps renumbered S0-S13
  (SPEC 6 maps them to Gate 0's P0-P23).


AMENDMENT A1 (R0567) - the root complex read only after its bridge reset is released; the VL805 taken off the bus after
any failure once the notify was sent, and kept off it while its BAR is sized; H7's comparison and H15's expectation
corrected; the SError checkpoints placed
======================================================================================================================

Status: RATIFIED by Francesco 2026-11-23. His words, as received, in the session's question dialog, to the questions of
  releases/R0567_USB_Board_Probe/docs/gate4/domande.txt (recorded in docs/gate4/risposte.txt): D1 (ratify A1, the spec's
  revision 5 and the S1b sheet) "a: ratifico (Recommended)"; D-B1 (A1.11, (a) or (b)) "a: spegni sempre (Recommended)";
  D2 (widen ADR-0088 S3 to the bootloader's PCIe state) "a: no (Recommended)"; D3 (the corrective's form) "a: R0567
  torna al Gate 1 (Recommended)". The text ratified is draft 4 (releases/R0567_USB_Board_Probe/docs/adr_0089_a1_draft.txt
  at dd1690fa, with its companion specs/usb_probe_rev5_delta.txt), placed here with A1.11 option (a) as chosen (both
  (a.1) and (a.2)) and option (b) kept only as the rejected alternative; the text is the one at the commit that places
  it. Draft 4 followed the blind Gate 2 attempt 3 on draft 3: PASS WITH CONDITIONS (C-1..C-5, N-1..N-10;
  docs/gate4/a1_blind_review_3.md; every item disposed by id in docs/gate4/a1_response_3.txt); attempt 2 (BLOCKED on one
  citation, a1_blind_review_2.md, a1_response_2.txt) and attempt 1 (BLOCKED on B-1 and B-2, a1_blind_review_1.md,
  a1_response_1.txt) before it. Every Circle line cited here was checked for its preprocessor branch at the pin
  (a1_response_2.txt, B-1); only branches compiled for RASPPI == 4 are cited as a BCM2711 witness.
  - What was his already (premises, not reopened): ADR-0089, RATIFIED 2026-11-23 ("a: ratifico (D1 a) (Recommended)",
    text at 3d080566), and every premise its status line lists; ADR-0088 as ratified (S1-S7); his standing rule
    "dobbiamo ridurre al minimo e all'essenziale i run sulla board".
  - His instruction for the draft, as received (2026-11-23), to "Preparo la correzione? Nel primo passo si legge solo il
    registro del reset, le altre letture vanno dopo il rilascio con un segnale per ognuna, e correggo le due attese
    sbagliate (H7, H15). Poi te la porto da ratificare, con una nuova immagine e un solo avvio.": "a: prepara la
    correzione (Recommended)". A1.11 went beyond that question (found by the blind review, B-1) and was put to him as
    D-B1.
Date: 2026-11-23.
Release: R0567 (P2 of Native USB Input), after sitting S1 FAILED (docs/gate4/s1_record.txt), returned to Gate 1 by his
  D3 a (as R0563 with ADR-0023 A3); frozen only after sitting S1b.
Form: an amendment of ADR-0089, in the shape of ADR-0023 Amendment A3 (R0563: a ratified decision corrected after its
  sitting failed, the release returned to Gate 1). Not a new ADR: the subject (the probe's PCIe path, D5, and its failure
  handling, D8) is ADR-0089's, ratified HAL architecture (Manifest §6.3); the review concurs.
Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent at the coordinator's request,
  for the drafts and for this placement; .claude/settings.json carries no model key; ~/.claude/settings.json sets
  effortLevel "high". Drafting and placing an amendment is Gate 1 work: a recorded deviation (CONCURRENT_RELEASE_PROTOCOL.md
  rule 14).

Citation forms are ADR-0089's. "S1R" = docs/gate4/s1_record.txt §n (D-n its defects). "INV" = docs/gate4/
s1_hang_investigation.txt §n (its hypotheses named I-H1..I-H5 here, apart from this ADR's H1-H18). "REV" = docs/gate4/
a1_blind_review_1.md. "C2" = the capture r0567_s1_p2_usbprobe.log (sha256 66470278...), S1's valid boot. Linux =
pcie-brcmstb.c at adc21867 (blob 9321280f); U-Boot = pcie_brcmstb.c at 55084065 (blob 1b03b0a7); Circle =
lib/bcmpciehostbridge.cpp at 7a81e1b4 (blob 49013d91, consult only); rpi = rpi-6.12.y dcc3a57b pcie-brcmstb.c (blob
59743e0a). Every source line cited was read at its pin (S1R 5.2; the lines added in draft 2 re-read 2026-11-23). Grades
as ADR-0089's, plus [OBS] for an observation of C2. "SPEC" = releases/R0567_USB_Board_Probe/specs/usb_probe.md,
revision 5 from this ratification. Where this amendment cites "usb_probe.md:<n>" or "pcie_rpi4.c:<n>", the line is at
revision 4 / 8b2642d9, as the drafts read them.

CONTEXT
-------

1. S1's reading (S1R). The probe image (stack a867917f, 99a2406b...) booted three times. Boots 1-2 (capture C1) ended on
   the marker "> S0 rc read" and he powered off early ("non ho aspettato a abbastanza, la schermata con i quadrati
   colorati dura almeno 1 minuto"): INVALID, two banners. Boot 3 (C2) ran to "[USBP] end" and to the desktop:
   S1 VERDICT FAIL (RESULT FAIL step=S3 reason=serror, SE). Every step's own PASS rule held; the FAIL is the SError
   criterion's: isr_a 0 on L0, 1 first on L5, the first checkpoint after L0.
2. What C2 established [OBS]: SW_INIT_1 read 0x00000003 before the probe touched it (bridge reset bit 1 and PERST# bit 0
   set); every other register S0 read (REVISION, STATUS, HARD_DEBUG, MISC_CTRL, RC+0x00, +0x08, +0x0C) read 0; after S1's
   release the same block read back every write (L3, L4: STATUS 0x80, MISC_CTRL 0x88003480), the link came up, the VL805
   answered, the notify worked, and No Op and Enable Slot completed with Success.
3. D-6 [OBS] (REV B-1; S1R D-6): the VL805's Command register read 0x00100000 before the notify (L8) and 0x00100146
   after it (L9): the notify's handler set Memory Space (bit 1), Bus Master (bit 2), and bits 6 and 8 (Intel 615212-003
   p.340 places Parity Error Response at bit 6 and SERR# Enable at bit 8 of the Command register [VENDOR, positions only;
   their effect on this device not known]). This REFUTES the premise of ratified D8.4, "Before S8 the device cannot
   master the bus (its bus-master bit is still the reset value read in S6)" (docs/adr/0089-native-usb-board-probe.md:
   454-455), and the spec's expectation on L9's cmd, "bits 1-2 clear expected: the device cannot master the bus yet"
   (usb_probe.md:543; also :367-368). Consequence under the ratified text: a FAIL at S7 after a notify ("link lost", "no
   firmware evidence") or at S8 before the Command write ("bar size", "bar type") returns without DISABLE, leaving the
   VL805 bus-master enabled behind the 4 GiB inbound window S2 programmed. That the controller is halted then (C2's L13
   read usbcmd=0 before S10) is [INF] for those paths, and spec :567 (L13) itself says "before S10 the controller may
   still be running from the firmware, which S10 tolerates by halting it". Draft 1 recorded the value (s1_record.txt,
   5.1) without acting on it; that was this Gate's omission.
   A SECOND CONSEQUENCE (REV attempt 2 C-3): S8 sizes BAR0/BAR1 (writes 0xFFFFFFFF, reads back, restores) while the
   Command register holds 0x00100146 (C2 L9, then L11), i.e. with Memory Space decode on; ADR-0089 D6.4 (:366-368)
   placed the notify "before the VL805's memory space is enabled", which the handler made untrue. No effect is expected
   [INF]: the probe makes no access to the device's memory during sizing, the bridge forwards only 0xF800_0000-
   0xFBFF_FFFF downstream (S5), and C2's S8 passed. What the one implementation read does (REV attempt 3 C-1; draft 3
   said "not read", wrongly: the object was in the local clone):
   Linux v6.12 adc21867, drivers/pci/probe.c (blob f1615805, read by this Gate as a plain object of the local clone,
   git show adc21867:drivers/pci/probe.c, no fetch): __pci_read_base (:176) reads Command and, if memory or I/O decode
   is on, writes it back with PCI_COMMAND_DECODE_ENABLE (= PCI_COMMAND_MEMORY | PCI_COMMAND_IO, :165) cleared before
   sizing (:188-194), sizes with all-ones (:198-201; a 64-bit BAR's upper dword :240-243), and restores the original
   Command afterwards (:250-251); skipped only for mmio_always_on; no preprocessor branch in :1-256. Grade: [S4-HYP]
   (ADR-0088 S4's third witness, "the S2 lineage ... the fields the bring-up uses": Command and the BAR), one witness.
   Its outcome is part of A1.11.
   Who made the change: the change across the notify is [OBS]; that the VideoCore's handler made it is [INF] (between L8
   and L9 the probe made no other WRITE: only the mailbox call, the link watch's STATUS reads, usb_probe.c:675, :695,
   and the device's configuration reads, :709; REV attempt 3 N-1). Consult-only corroboration that 0x146 is the usual
   "enable" set: Circle's enable_device writes PCI_COMMAND_MEMORY | MASTER | PARITY | SERR (:795-800; values 0x2, 0x4,
   0x40, 0x100 in include/circle/pci_regs.h:43-50) and the same set on the root port in enable_bridge (:728-731); both
   unconditional (no preprocessor branch) [HYP, consult only].
4. What the lineage does [HYP, one witness; read at the pins]. Before the bridge reset is released, every access each
   implementation makes is to SW_INIT_1 (0x9210):
   - Linux: the bridge function :764-766 (readl, writel of SW_INIT_1), called first from probe :1846 and in setup :1039;
     PERST# through perst_set (:1045), whose BCM2711 binding is brcm_pcie_perst_set_generic (bcm2711_cfg :1699-1705),
     a readl and writel of SW_INIT_1 only (:813-820); the release :1054-1055; the first other access :1059 (HARD_DEBUG).
   - U-Boot: the bridge function :217-222 (setbits/clrbits of SW_INIT_1) called at :606 and :618; PERST# at :610 through
     the BCM2711 binding (bcm2711_cfg :858-862) brcm_pcie_perst_set_generic :152-160 (SW_INIT_1 only); the first other
     access :621-622 (HARD_DEBUG).
   - Circle (RASPPI == 4 branches): pcie_bridge_sw_init_set :911-918 (wr_fld_rb on SW_INIT_1, :917) called at :422 and
     :432; pcie_perst_set :926-931 (wr_fld_rb on SW_INIT_1, :929-930) at :426; the first other access :434 (HARD_DEBUG),
     REVISION at :438-439.
   Linux states the dependency for HARD_DEBUG: "Take bridge out of reset so we can access the SERDES reg" (:1584, then
   :1588). The ratified S0 (usb_probe.md:289; ADR-0089 D5.1 "read before touching (U10)") read seven other offsets first;
   the Gate 0 design that chose it considered the link and not the bridge reset (gate0_research.md:109-114; S1R D-1).
5. The primary source is silent (protocol A-i, A-v; REV C-6): the BCM2711 ARM Peripherals rel. 4 (sha256 d6e16ea0...;
   its text layer bcm2711.txt) has 19 lines matching "pcie" (case-insensitive): the table-of-contents line :279 and 18
   in the address map (:565-608), DMA channel 11's PCIe access (:5807) and the ETH_PCIe interrupt routing (§6.2.5,
   :8479-8940); it describes no root-complex register and no reset (REV attempt 2 N-1).
6. What is inferred, not established [INF] (S1R 5.3): that C2's zeros are the bus's answer to accesses behind the reset;
   that the minute-long stall (his words; C1, C2) was spent in those accesses; that C2's SError came from them (the
   capture shows only that it was pending by L5; L0's sample preceded the two mailbox calls of L1, S0, S1, S2 and S3).
   The rpi :413-419 comment ("... turning off PCIe controller #1 prevents access to the RESCAL register blocks ...
   depending upon the bus fabric we may get a timeout (UBUS/GISB), or a hang (AXI)") names no chip; the quirk it
   explains, CFG_QUIRK_AVOID_BRIDGE_SHUTDOWN, is set only in bcm2712_cfg (rpi :2233-2239, :2239). It is an analogy from
   another chip's configuration, not a premise.
7. Two expectations of this ADR were wrong and S1 showed it: H7's comparison (S5 compared the whole dword at RC+0x04,
   Command and Status together, and the Status half's bit 4 read 1; S1R D-2); H15's "at high speed after Run", which
   contradicts xHCI 1.2c for a USB2 protocol port (S1R section 6, D-3).
8. Not a premise: the rpi-eeprom release notes on the bootloader leaving the RC in reset (rn2711.md:902-905, an item
   headed "... on CM4", "except for USB-MSD mode"; :1198-1199). ADR-0088 S3 admits rpi-eeprom for another subject;
   widening it was his question D2, answered "a: no (Recommended)": not widened. The board's own L2 already says the bridge
   was in reset at this (SD-card) handover.


DECISIONS (RATIFIED 2026-11-23; A1.11 option (a))
-------------------------------------------------

A1.1 S0 reads SW_INIT_1 alone.
   After L0 and L1 (unchanged but for L1's isr_a, A1.7), S0 prints the marker "> S0 rd swinit" (usbp_marker: the line,
   then uart0_tx_flush, D8.1) and makes ONE read, SW_INIT_1 (RC+0x9210). Line L2 becomes
     [USBP] rc pre swinit=0x<8> t_us=<dec> isr_a=<b>
   ("rc pre" keeps its meaning: the root complex as the firmware leaves it; that is now the reset register only). Never a
   FAIL. U10 ("the state the firmware leaves", findings.md:864-866) is answered by this value FOR AN SD-CARD HANDOVER:
   C2 read 0x00000003. That the link is down when bits 1:0 read 11 is inferred through H3 [HYP]; a USB-boot handover,
   where the bootloader may leave the RC out of reset (the rpi-eeprom line of Context 8, not a premise), is not covered
   by S1 or S1b (REV C-8). No branch on the value: S1 asserts and releases the reset whatever L2 reads (A1.2 is
   unconditional).

A1.2 THE RULE: no root-complex offset other than 0x9210 is accessed while SW_INIT_1 bit 1 may be set.
   Precisely: (i) from the probe's start until a read of SW_INIT_1 that FOLLOWS S1's own release write shows bit 1 = 0,
   the probe makes no read and no write of any offset of the root complex's block (RC + 0x0000..0x930F) other than
   0x9210; (ii) after that read, no write of SW_INIT_1 sets bit 1. Today's later write of SW_INIT_1, S3's
   rmw(SW_INIT_1, 0x1, 0) (pcie_rpi4.c:220; usb_probe.md:326), complies: its mask 0x1 writes bit 1 back as it was read
   (0). DISABLE does not touch SW_INIT_1. (Draft 1 said "S2-S13 and DISABLE never touch SW_INIT_1", which was false for
   S3; REV C-1.)
   Grade: [CONV], with the lineage's order as its reason (Context 4), and what each citation carries stated (Manifest
   §6.4): Linux :1584-1588 carries it for HARD_DEBUG (0x4204) only; the lines of Context 4 carry the ORDER (every access
   before the release is to SW_INIT_1, the release precedes the first other access); C2 [OBS] is consistent with it and
   is not a proof of it (A1.10).
   NOT CLAIMED: that every offset other than 0x9210 is inaccessible in reset. No source read names which offsets answer
   with the bridge in reset (INV 4.4 (2)); the BCM2711 datasheet is silent (Context 5). Register row R-USBP-RCRESET.

A1.3 S1's release, guarded by its own readback [CONV].
   S1 as ratified (assert bits 1:0, wait 200 us, release bit 1, clear SERDES_IDDQ, wait 200 us), with one addition the
   rule needs: the readback of the release rmw (SW_INIT_1, allowed) is tested BEFORE HARD_DEBUG is touched. If bit 1
   still reads 1: L3 is printed with hdbg=none ok=0, then FAIL(1, "bridge reset") (no DISABLE: no notify has been sent),
   and no other root-complex access is made. Otherwise HARD_DEBUG's rmw and the wait, as ratified. L3 becomes
     [USBP] rc reset swinit=0x<8> hdbg=<0x<8>|none> ok=<b> isr_a=<b>
   ok as ratified (SW_INIT_1 & 0x3 == 0x1 and SERDES_IDDQ clear); with hdbg=none, ok=0.
   Grade [CONV] (REV N-6): no lineage source tests this readback. Circle reads SW_INIT_1 back after each write and
   discards the value (wr_fld_rb, :1080-1084, used at :917 and :929-930); Linux and U-Boot do not read it back.

A1.4 S1r: the reads moved out of S0, after the release, each behind its own marker.
   After L3 (so after S1's second 200 us wait) and before S2's marker, a reading part of S1 (named "S1r" in the text; its
   markers carry step 1, so every "FAIL S<n>" and step number of SPEC 6 stays as ratified):
     "> S1 rd rev"     REVISION   RC+0x406C   (after the release: Circle :438-439; Linux reads it later, :1884)
     "> S1 rd status"  STATUS     RC+0x4068   (S2 already reads it before PERST# release, SPEC 6 S2; C2 L4 0x80 [OBS])
     "> S1 rd hdbg"    HARD_DEBUG RC+0x4204   (Linux :1059, :1588; C2 L3 [OBS])
     "> S1 rd miscctl" MISC_CTRL  RC+0x4008   (Linux :1086 readl in setup, before PERST# release; C2 L4's rmw [OBS])
     "> S1 rd id"      RC+0x0000
     "> S1 rd class"   RC+0x0008
     "> S1 rd hdr"     RC+0x000C  (the root port's own configuration header)
   The three header dwords come last. Their witnesses (REV N-1): root-bus configuration accesses are not guarded by
   link-up (Linux :710-712); offsets of the same RC_CFG region are read in setup before PERST# is released by Linux
   (:1136 PRIV1_LINK_CAPABILITY, :1145 PRIV1_ID_VAL3, :1182 VENDOR_SPECIFIC_REG1; unconditional in brcm_pcie_setup,
   before the link is started) [HYP]; Circle, in its RASPPI == 4 build, calls set_gen (:591, unconditional), whose body
   (:1022-1032) reads the root port's capability registers at 0x00AC + PCI_EXP_LNKCAP (12) and 0x00AC +
   PCI_EXP_LNKCTL2 (48) (BRCM_PCIE_CAP_REGS 0x00ac at :41; include/circle/pci_regs.h:520, :660), i.e. RC offsets 0xB8
   (32-bit) and 0xDC (16-bit), before PERST# is released at :638 (unconditional) [HYP]; and C2's L4 read Linux's three
   back with PERST# asserted (linkcap 0x04DC, idval3 0x043C, vreg1 0x0188) [OBS]. (Draft 2 cited Circle :586, :598,
   :608: they lie inside "#if RASPPI >= 5" and run on the BCM2712 only; withdrawn, REV attempt 2 B-1.) That offsets
   0x00, 0x08 and 0x0C of the same region answer likewise is [INF] (no source reads them before link-up).
   Each marker is printed and flushed before its read, so a stall names the register. Then ONE line, L3r:
     [USBP] rc released rev=0x<8> status=0x<8> hdbg=0x<8> miscctl=0x<8> id=0x<8> class=0x<8> hdr=0x<8> t_us=<dec> isr_a=<b>
   (named L3r after L3, as L17r follows L17; REV N-2. The keyword "rc released" is kept; L9b's ratified "rc post" is not
   renamed.)
   POST-RESET SEMANTICS: the values with the bridge released and PERST# asserted, before S2 configures anything. They are
   NOT the firmware's handover state (that is L2's SW_INIT_1 alone) and are not compared with anything; INFO, never a
   FAIL. Linux :1141-1143 says the RC's class shows "EP mode" until ID_VAL3 is written (S2), so class here is not expected
   to read 0x060400 [HYP; INFO only, no row].

A1.5 H7's comparison masks the Status half of the Command/Status dword.
   S5's check of RC+0x04 compares the Command register only: (w & 0x0000FFFF) against (r & 0x0000FFFF). The full w/r
   stays printed on L7 (cmd=<w/r>). The mask is the macro that already exists, PCIE_RPI4_CMD_HALF 0x0000FFFFu
   (pcie_rpi4.h:100 at 8b2642d9, used by S5's write at pcie_rpi4.c:310; it carries no citation today, a gap against
   SPEC 1's "with its citation beside it", closed by this change), its comment given these citations:
     - the Type 1 header (the root port): "4h 2 PCI Command (PCICMD)", "6h 2 PCI Status (PCISTS)" - Intel 615212-003,
       Table 14-1, PDF p.336 [VENDOR; ADR-0088 S3's subject, "only the offsets and bit positions of standard PCI
       configuration-header fields"]. The Command field's size alone, 2 bytes at 4h, carries that bits 31:16 of the dword
       are not Command (REV N-12); the Status field at 6h is also named by xHCI Figure 5-1 (S3's guard);
     - the Type 0 header (the VL805, for the same layout): "Status | Command" at 04h - xHCI 1.2c §5.2.1, Figure 5-1,
       p.340 [PRIMARY, ADR-0088 S1].
   WHAT IS NOT USED: the access type of the Status bits. Intel p.341-342 describes them for its own device (CAPL bit 4 "RO
   ... Hardwired to 1"; DPE, SSE, PMDPE RW1C), but access types are outside S3's subject wording, and the PCI-SIG text is
   unobtained (ADR-0088 S4). The mask needs no access-type claim: the probe compares the register it wrote (Command,
   15:0) and not one it did not mean to set (Status, 31:16; written 0 by SPEC 6 S5's own convention). C2 read Status bit
   4 = 1 on the root port (L7) and on the VL805 (L8, L11, LD) [OBS]. No new source and no widening is needed.
   Unchanged: L9b's re-read of RC+0x04 is still compared whole against S5's readback (a Status bit that changes across
   the notify stays a finding); the reader's H7 rule (hdr, class, diff=none). A dated note at D5.2 (:267) says that for
   RC+0x04 "the register written" is the Command half (REV N-9).

A1.6 H15's expectation corrected to what the board's topology implies.
   Port 1 is the VL805's USB 2 protocol port (C2 L14: major 2, port 1, count 1, IHI 1 [OBS]), behind which sits the
   VL805's internal hub ("The USB 2.0 lines on all four ports are connected to a single USB 2.0 hub within the VL805",
   usb-bus-on-raspberry-pi.adoc:34 at 97485d97 [VENDOR], as gate0_research.md:466-469 records). The chain (REV C-9):
   - S10's HCRST resets PORTSC: the register "is only reset by platform hardware during a cold reset or in response to a
     Host Controller Reset (HCRST)" (xHCI 1.2c p.371) [PRIMARY]. That this reset is what moved port 1 from L15 (before
     S10: CCS 1, PED 1, U0, speed 3, PRC 1 [OBS]) to the state L22 reads is [INF] on p.371's rule (REV attempt 2 N-5).
   - For a USB2 protocol port with a device connected and no port reset [PRIMARY]: CCS is asserted on the
     Disconnected-to-Disabled transition (p.371, footnote 81); in the Disabled state "software shall reset the port (PR =
     '1') to transition PED to '1'" (p.372); "software shall write a '1' to this flag to transition a USB2 port from the
     Polling state to the Enabled state" (PR, p.373); the Disabled state is shown as PLS Polling, "PP and CCS = '1', and PE
     and PR = '0' for a USB2 port" (Table 5-28, p.380, footnote 99); the Port Speed "field is invalid on a USB2 protocol
     port until after the port is reset" (p.376). The probe resets no port.
   - The event: "The Connect Status Change (CSC) bit shall be asserted if there is any connection change" and a status
     change bit's assertion leads the xHC to generate a Port Status Change Event (§4.19.2, p.292) [PRIMARY]; "Port Status
     Change Events cannot be generated if the xHC is stopped (HCHalted (HCH) = '1')" (p.371) [PRIMARY]. That the VL805
     emits the event for port 1 once Run is set (the generation condition, PSCEG, is given in Table A-2, not read) is
     [HYP]; C2 showed one (type 34, port 1, code 1) [OBS].
   H15 becomes: "after Run, without a port reset, port 1 reports the connection of the internal hub: CCS 1, PED 0, PR 0,
   PLS 7, PP 1 [PRIMARY rule, the VL805's behaviour HYP]; and a Port Status Change Event for port 1 [HYP]; the speed field
   is not judged (p.376)". Board check: L19, L22. High speed is read only after a port reset, which is P3's.

A1.7 The SError criterion kept; more checkpoints, stated as what they can show.
   The criterion stands as D8.3 states it (a 1 after L0's 0 makes the RESULT FAIL; L0 = 1 makes it UNREADABLE). isr_a is
   added to L1 (after the DMA check and the two mailbox calls), L2 (after the SW_INIT_1 read), L3 (after S1), L3r (after
   S1r) and L4 (after S2). What a checkpoint shows (REV C-3): that an SError was PENDING BY checkpoint k. An SError is
   asynchronous; no source read bounds the time from the access that causes it to its becoming pending, and every
   segment between checkpoints also holds UART MMIO writes (the markers and lines). So the first checkpoint reading 1
   bounds the cause to accesses made before it, not to the segment just before it; the first 0-to-1 checkpoint is the
   latest segment in which the SError can have become pending.
   Limit, stated: ISR_EL1.A stays 1 once an SError is pending (DAIF.A masked; C2: L5 to L24 all read 1 [OBS]), so a boot
   shows its FIRST SError only. The RESULT's step=S<n> is, as today, the step of the last marker before the first 1; the
   reader's SE row names the line ("pending by L<k>").

A1.8 The reads' own durations printed (a convention).
   L2's t_us is the SW_INIT_1 read's own duration; L3r's t_us is the sum of the seven reads' own durations, each from
   just before its load to just after it (the markers' flushes excluded) [CONV: so that a read that is slow but returns,
   as C2's are inferred to have been, is measured on the line instead of being inferred from his watch].
   The second timestamp of each read is taken after a DSB SY (REV N-7): usbp_hw_now is "isb; mrs CNTPCT_EL0" with no DSB
   (usb_probe_hw.h:57-62), and an ISB does not wait for an outstanding load, so without the barrier the timestamp may be
   read before a stalled Device load completes [INF]. The seam gains one function, usbp_hw_now_sync (dsb sy; isb; mrs
   CNTPCT_EL0), board-inline in usb_probe_hw.h and defined in the host fake, where it advances the fake clock g_t as
   usbp_hw_now does (fake_xhc.c:136), so the goldens' t_us are deterministic (REV attempt 2 N-3); nothing else of the
   seam changes.

A1.9 The host proof.
   The fake controller (tests/host/fake_xhc.c) models, from C2 [OBS]: SW_INIT_1 = 0x00000003 at the start (today it starts
   at 0, :94); the Status half's bit 20 read-only 1 at RC+0x04 (today a plain store, :96, :559; the VL805's 0x04 already
   reads it, :462); the VL805's Command = 0x00000146 after a recognised notify (today 0 until S8, :105; A1.11); port 1
   after Run 0x400202E1 with one type 34 event for port 1. It records a VIOLATION:
     - on any read or write of a root-complex offset other than 0x9210 while its SW_INIT_1 bit 1 is set; the check comes
       FIRST in the RC branches of usbp_hw_rd32 and usbp_hw_wr32, before the STATUS, MDIO and EXT_CFG special cases
       (:503-511, :533-555; REV C-2); such a read returns 0 and sets the fake's ISR_EL1.A, a model of C2's association
       [INF], so the transcript also shows the SError FAIL; the KILL is the violation;
     - on any write of SW_INIT_1 that sets bit 1 after the guard read (A1.2 (ii); REV C-1).
   Its end-of-scenario rule extends to A1.11's choice: under (a), Command = 0 at the end of every scenario that sent a
   notify with the link up at the end. Under (a) the fake also records a VIOLATION "BAR sized with memory decode on" on
   any write of 0xFFFFFFFF to the device's 0x10 or 0x14 while its Command bit 1 is set (A1.11 (a), the pre-sizing
   write).
   New scenarios: nominal (regenerated golden); the handover with SW_INIT_1 = 0 (no branch, the same lines but L2's
   value); the bridge reset stuck (FAIL S1 "bridge reset", L3 hdbg=none, no violation); an SError at the mailbox (pending
   by L1); an SError at the SW_INIT_1 read (pending by L2); under (a), FAIL S7 "no firmware evidence" with DISABLE's
   configuration half (LD rs=skipped why=caplen, cmd 0x00000000 read back), and FAIL S7 "link lost" with the link still
   down (LD rs=skipped why=link hch=skipped cmd=link-lost, no configuration access; REV attempt 2 C-1); the nominal
   script under (a) shows the pre-sizing write on L11.
   Mutants: K29 the ratified S0 restored (the seven reads before S1) - killed by the violation; K30 S1r placed before
   S1's release; K31 S1's release guard removed (the stuck scenario touches HARD_DEBUG in reset); K32 H7's mask removed
   (the nominal golden reads diff=cmd); K33 one S1r marker removed; K34 the reader's H15 rule restored to "speed 3"
   (T-READ); K35 (under (a)) DISABLE skipped on a FAIL after the notify and before S8 - killed by the end rule (Command
   0x146 left); K36 S3's release written rmw(SW_INIT_1, 0x3, 0x2) (bit 1 set again) - killed by the second-half
   violation; K37 only STATUS read moved before S1's release - killed by the violation, which the STATUS special case
   would hide if the check did not come first; K38 (under (a)) the pre-sizing Command write skipped - killed by the
   "BAR sized with memory decode on" violation (nominal script: the handler's 0x146 is set).
   This proves the ORDER and the scope of DISABLE on every path of the probe; it proves nothing about the BCM2711 (no
   host model of its bus exists).

A1.10 Sitting S1b: one boot, what it can and cannot decide.
   One boot of the corrected probe image (the sheet: specs/usb_probe_rev5_delta.txt, part C), capture
   r0567_s1b_usbprobe.log, the UART capture started before power-on, one power-on, at least 3 minutes before a hang is
   declared. Its banner name is r0567-s1b-usbprobe (build_identity_r0567.sh's PROBE_NAME, :42, and its comments :21,
   :93, amended where they live; the reader checks " usb-probe=on" only; REV attempt 2 N-7). The image is R0567 ALONE on main as it will be at Gate 3 (main d8918716 carries R0569, FROZEN 2026-11-23,
   merge 2ed778d4), so it contains R0569's long names too; no stack (REV N-10). It CANNOT confirm I-H1 (that accesses
   behind the reset stall and raise an SError): A1.2 forbids the access that would show it, and a deliberate read behind
   the reset is not proposed (Alternatives). It CAN show: the handover state again (L2, H18); whether every read made
   after the release returns, and how fast (L3r's t_us; a stall names its register); whether an SError is pending, and
   by which checkpoint (A1.7); the notify's effect on the Command register again (L8 against L9, E2); under A1.11 (a),
   the pre-sizing write's readback (L11); H7 and H15 under
   their corrected rules; the rest of the probe as C2 read it.

A1.11 The VL805 taken off the bus after any FAIL once a notify was sent, and kept off it while its BAR is sized - OPTION
   (a), HIS CHOICE (domande.txt D-B1: "a: spegni sempre (Recommended)"); option (b) is kept below only as the
   alternative rejected.
   The facts (Context 3, D-6 [OBS]): after the notify the device's Command register has Memory Space (the device answers
   accesses to its BAR's address range) and Bus Master (the device may itself read and write RAM) set, by the firmware's
   handler [the change OBS, its author INF]; ratified D8.4 runs DISABLE only from S8's Command write on; S8 sizes the BAR
   with that decode on.
   THE "NOTIFY SENT" FLAG (REV attempt 2 C-4): set immediately BEFORE the first usbp_prop call of tag 0x00030058 (form A),
   i.e. after the "> S7 notify A" marker and before the mailbox message, matching G1's "past M(S7 notify A)" in the
   reader; so a refused or failed transport also runs DISABLE afterwards (harmless: the link is checked first).
   (a) CHOSEN (D-B1 a), both parts:
     (a.1) DISABLE runs on EVERY FAIL after the flag is set (S7 "link lost", S7 "no firmware evidence", S8 "bar size"
       and "bar type", and every later FAIL as today), and at the end of S13 as today:
       - its CONFIGURATION HALF (the device's Command register written 0: memory decode and bus master off, the Status
         half written 0; read back) runs with the link checked first; with the link down no configuration access is
         made and LD prints cmd=link-lost (as ratified, 6.2 (2));
       - its MMIO HALF runs only under the conditions D8.4 already gives, evaluated in their order (6.2 (1); usb_probe.c
         :515-517). Before S8's validity test (S7's FAILs, and S8's "link lost", "bar size", "bar type"; REV attempt 3
         C-4): with the link up, clause (ii) fails (no caplen has passed S8's validity test), LD prints
         rs=skipped why=caplen hch=skipped; with the link down, clause (i) fails, LD prints rs=skipped why=link
         hch=skipped cmd=link-lost (REV attempt 2 C-1). No new LD token.
     (a.2) S8 writes the device's Command register 0 (with the link checked, read back) BEFORE it sizes BAR0/BAR1, so the
       BAR is sized with memory decode and bus master off; S8's later write of 0x00000006 after BAR0 is placed is
       unchanged. The readback is printed on L11 (a new token cmd0=<w/r>, before bar0_size); a readback with bits 1-2
       not clear is printed, not a FAIL (sizing proceeds; the state is then (b)'s). The reader records cmd0 as an INFO
       row (bits 1-2 of the readback shown), not a verdict term (REV attempt 3 C-3). cmd0 is NOT printed on a FAIL that
       returns before L11 (S8's "link lost", "bar size", "bar type"): those FAILs print LF, LD, L24 as today (C-4).
       BEYOND LINUX, stated [CONV] (REV attempt 3 C-1): Linux clears only memory and I/O decode while sizing, keeps Bus
       Master, and restores the old value (probe.c :188-194, :250-251); (a.2) writes the whole dword 0, clearing Bus
       Master and bits 6 and 8 too, and S8 later writes 0x00000006 rather than restoring 0x146. Reason for the
       difference: (a.1)'s - the device is kept off the bus until the probe itself enables it, after BAR0 is placed.
       Not detected, stated (REV attempt 3 N-6): a firmware rewrite of Command after cmd0's readback and before S8's
       0x6 write; C2's L11 readback 0x00100006 is consistent with none (one boot) [OBS].
     Reason: the firmware's handler, not the probe, enabled the device on the bus, behind an inbound window that covers
     all of RAM; no new kind of access is added - the same configuration write, with the link checked first, that the
     probe already makes after S8's Command write on every FAIL and at the end of S13. (a.2) sizes the BAR in the state
     the ratified D6.4 assumed.
     COSTS of (a) (REV attempt 3 C-5): on the S7 paths the link has just been seen unstable, so the configuration write
     runs with the same check-then-write race as every bus-1 access [INF: Linux :714-716 carries only the check and
     "An access to our HW w/o link-up will cause a CPU Abort", not the race; REV attempt 3 N-2]; S8 makes one more
     configuration write and readback, and L11 gains a token; the fake gains a rule, scenarios change, and two mutants
     (K35, K38) are added.
   (b) REJECTED by his D-B1 a, recorded as the alternative not chosen: keep D8.4's scope and S8 as ratified; correct only the premise, and carry the residual risk as a register row for
     P3 (R-USBP-NOTIFYBME: "after the notify the VL805 has Memory Space and Bus Master set [OBS C2]; a FAIL at S7 or at
     S8 before the Command write leaves it so; S8 sizes its BAR with decode on; P3's driver must clear it on its failure
     paths and before sizing"). Reason: no code path changes beyond A1.1-A1.10; the probe image is a research image
     booted only at his sittings; and for the BAR sizing, no effect is expected [INF: no access to the device's memory
     during sizing; the bridge forwards only 0xF800_0000-0xFBFF_FFFF downstream; C2's S8 passed]. Against it, stated: the
     one implementation read, Linux, does disable decode while sizing (probe.c :188-194, [S4-HYP]); Circle writes the
     BAR directly without sizing (enable_device :757-759; consult only), so it is no witness either way (REV attempt 3
     N-7). COSTS of (b): a FAIL at S7 or at S8 before the Command write leaves the device bus-master enabled behind an
     inbound window over all of RAM; the BAR is sized with decode on, which Linux avoids. What (b) does NOT
     rest on (REV attempt 2 C-2): that the controller is halted on those paths. The spec's own premise is the opposite
     possibility - "before S10 the controller may still be running from the firmware, which S10 tolerates by halting
     it" (usb_probe.md:567, L13; the fake models it, hch0_before_reset, test_usbp_seq.c:130); C2 read usbcmd=0 before
     S10 in one boot only. Under (a), a running controller is still cut off the bus, because the configuration half
     runs even when the MMIO half is skipped; under (b), on those paths, it is not.
   Common to both options, applied: D8.4's sentence "Before S8 the device cannot master the bus (its bus-master bit is still the reset
   value read in S6)" (:454-455), D6.4's "before the VL805's memory space is enabled" (:366-368) and the spec's L9
   expectation (usb_probe.md:367-368, :543) are corrected by dated notes to the observation: "after the notify the
   device's Memory Space and Bus Master are set (C2: 0x00100146), by the firmware's handler [INF]". The reader gains a
   flag E2 on L9/L10: "the notify set the device's memory decode / bus master (cmd bits 1-2 = <b><b>)", INFO, not a
   verdict term; when the line prints cmd=none (the link down, no bus-1 read) E2 reads "not applicable" (REV attempt 2
   N-4). The fake models 0x146 after a recognised notify (A1.9).

ALTERNATIVES CONSIDERED (Manifest §7.5; REV C-5)
------------------------------------------------

- Read the seven registers in S0 when SW_INIT_1 bit 1 reads 0 (INV 6 (b)). It would keep the firmware-state reading
  for a handover that leaves the bridge released (a USB boot); S1 and S1b are SD-card boots (bit 1 = 1 on C2), so the
  branch would never run at these sittings and would add an untested path. Rejected.
- A deliberate read behind the reset, to see the stall and the SError on purpose (INV 6 (d)). It would test I-H1
  directly but costs the rest of the boot's reading (a stall of a minute or more, an SError pending that blinds every
  later checkpoint) and decides nothing the probe or P3 needs: A1.2 avoids the access either way. Rejected.
- Drop S1r entirely. The values after the release are the only reading of REVISION in the probe (P3's driver may need
  the hardware revision: Linux reads it at :1884 and tests it at :1885) and of the block's post-reset state; S1r costs
  seven markers and no FAIL path. Rejected; kept INFO.
- Drop only the three header reads (S5 reads the same three dwords after link-up). Smaller exposure (they are the
  least-witnessed reads, A1.4), at the cost of the header's post-reset values. Not chosen: their region answered with
  PERST# asserted on C2 (L4's three RC_CFG readbacks) and each has its own marker; the blind Gate 2 (attempts 2-3) kept them.
- Rename L9b instead of naming the new line "rc released". L9b is ratified and already read on the board; renaming it
  moves a working line for no gain. Rejected (REV N-2 concurs).
- No readback guard in S1 (release, then HARD_DEBUG at once, as Linux and U-Boot do). A stuck bit 1 would then let
  HARD_DEBUG be touched in reset, breaking A1.2 on exactly the path where it matters. Rejected.
- For A1.11, option (b) above: rejected by his D-B1 ("a: spegni sempre (Recommended)").


WHAT DOES NOT CHANGE
--------------------

D1-D4, D6 except D6.4's dated note (A1.11), D7, D9's one-boot form, D10; D5.3-D5.4; D8.2, D8.5, D8.6; D8.4's guard order of the MMIO half; S2-S13 of
SPEC 6 except S5's comparison (A1.5), L4's added isr_a, and (under A1.11 (a)) where DISABLE is run and S8's pre-sizing
write; the memory map, the
DMA block, the notify, the evidence rule; the build option and its refusals; the byte-identity of the default images
(AMINDS_USB_PROBE stays OFF; A1 touches only files built under it, and the identity proof is re-run against the shipped
image of the base, A1.12); ADR-0088 (unless his D2 is b); ADR-0084 D3.5's amendment (Amends row 1); the Manifest; the
Roadmap (its P2 row's "the root complex's status read before it is touched (U10)" is met by SW_INIT_1's read; not
edited).

A1.12 The base moves (a fact for Gate 3, REV N-10): main is at d8918716 with R0569 FROZEN (merge 2ed778d4; shipped image
   kernel8-r0569-shipped.img, sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a, recipe
   releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh, F name r0569-f). Gate 3 merges main into the
   corrective before its code commit (not now). AT-2's identity then compares F against kernel8-r0569-shipped.img; R0567's
   build_identity_r0567.sh refuses any shipped recipe later than R0565's (:56-58) and pins R0565's image (:39-40, :141),
   so it is amended where it lives (R0569's recipe and name, its sha256; its header comments :13 and :18, which name
   R0565, by the same dated amendment; REV attempt 2 N-8), with a dated comment. check_cck_structure.sh's
   base did not move at R0569's freeze (its record, gate5_freeze.md section 5: "THE BASE IS NOT MOVED"; 8d83b210).


RATIFIED TEXT THAT CHANGES (dated notes placed in this file at R0567's reopened Gate 1, 2026-11-23, option (a);
the drafts said "at the corrective's Gate 3": the coordinating session placed them at Gate 1, before any code, as his
D3 a returns R0567 to Gate 1; the content is the same)
------------------------------------------------------------------------------------------------

ADR-0089 (docs/adr/0089-native-usb-board-probe.md, as at 3d080566 / placed at 70ea5d12):
| where | ratified text | change |
| status :4-15 | "RATIFIED ... revision 4" | a dated note: "Amendment A1 RATIFIED <date> (<his words>)", text at <commit> |
| D5.1 :260 | "read before touching (U10)" | "SW_INIT_1 alone read before touching (U10, A1.1); the root complex's other registers read after the bridge's release (S1r, A1.4); no other offset accessed while bit 1 may be set (A1.2)" |
| D5.2 :267 | "Every register written is read back" | note: for RC+0x04 the register written is the Command half (A1.5) |
| D5 (new item 5) | - | A1.2's rule and its grade, and A1.3's guard |
| D8.1 :425-427 | "Every step prints a marker ... BEFORE its first risky access" | "... and in S0 and S1r before EACH read (A1.1, A1.4)" |
| D8.3 :429-435 | the checkpoints "at the checkpoints of SPEC 7" | the list gains L1, L2, L3, L3r, L4 (A1.7), "pending by", and the first-SError limit |
| D8.4 :438 | "on every FAIL after S8's write of the VL805's Command register" | (a): "on every FAIL after the first notify was sent (A1.11)"; (b): unchanged |
| D6.4 :366-368 | "before the VL805's memory space is enabled" | both options: note "the notify's handler sets Memory Space (C2 L9); (a): S8 clears it before sizing (A1.11 (a.2)); (b): the BAR is sized with decode on, R-USBP-NOTIFYBME" |
| D8.4 :454-455 | "Before S8 the device cannot master the bus (its bus-master bit is still the reset value read in S6)" | both options: "After the notify the firmware's handler sets Memory Space and Bus Master (C2 L9 0x00100146, A1.11)"; (a) adds "so DISABLE's configuration half runs from the notify on"; (b) adds "a residual risk, R-USBP-NOTIFYBME" |
| hypothesis register H1 :484 | board check "L2 printed at all (no hang, no FATAL)" | "L2 printed (SW_INIT_1 answered) and L3r printed (the block answered after the release); REFUTED at a hang or FATAL at an S0/S1r marker, the register named" |
| hypothesis register H7 :490 | fact and check unchanged | note: "L7's comparison is the Command half (A1.5)" |
| hypothesis register H15 :499 | "the internal hub connects on port 1 at high speed after Run [INF] from H12" | A1.6's fact, witness and check |
| hypothesis register (new) H18 | - | "the bridge reset and PERST# are asserted at handover after an SD-card boot (SW_INIT_1 bits 1:0 = 11)" - [OBS] C2 L2; board check L2; never steers control flow (A1.1) |
| conventions table :530 | "ISR_EL1 checkpoints at the start of S0 (L0, the baseline, D8.3), after S3, S6, S7, S11, and in the RESULT line" | "... L0; L1, L2, L3, L3r, L4 (A1.7); after S3, S6, S7, S11; the RESULT line" |
| conventions table (new rows) | - | the S1r order (header dwords last, A1.4); the reads' durations with a DSB (A1.8); the per-read markers (A1.1, A1.4); the S1 readback guard (A1.3) |
| REGISTER :582 | "H1-H17 above" | "H1-H18 above" |
| REGISTER (new rows) | - | R-USBP-RCRESET; under (b) R-USBP-NOTIFYBME |
| REVISION LOG :595 | - | "Amendment A1 (<date>): A1.1-A1.12 after S1 FAILED (s1_record.txt)" |
Also changed (texts of the same ratification at 3d080566): the spec (revision 4 -> 5: specs/usb_probe_rev5_delta.txt,
parts A-B); the sitting plan (docs/gate1/sitting_plan.md is superseded for S1b by the delta's part C, the old sheet kept
as S1's record); the Release Document (AT-1 gains A1's ratification before code; AT-2's shipped image; AT-9: the log
name r0567_s1b_usbprobe.log and S1b; its status line).

New register rows:
| R-USBP-RCRESET (new) | A1.2's rule rests on the lineage's order and on C2's association, not on a source that names which root-complex offsets answer with the bridge in reset (the BCM2711 datasheet is silent, Context 5); I-H1 is not confirmed and S1b does not test it (A1.10). P3's driver inherits the rule | P3 | P3's Gate 0, or a source found later that states the BCM2711's behaviour in reset |
| R-USBP-NOTIFYBME (NOT ENTERED: it existed only under A1.11 (b), rejected by his D-B1 a) | after the notify the VL805 has Memory Space and Bus Master set [OBS C2]; a FAIL at S7, or at S8 before the Command write, leaves it so behind the 4 GiB inbound window; S8 sizes its BAR with memory decode on [no effect expected, INF], which Linux avoids (probe.c :188-194, :250-251, [S4-HYP]) | P3 | P3's Gate 0 (its failure paths and its BAR sizing) |


CONSEQUENCES
------------

- The firmware-state values of REVISION, STATUS, HARD_DEBUG, MISC_CTRL and the root port's header are given up for
  good under A1.2: no probe built on this rule reads them before S1's release. C2's L2 holds the only reading made, and
  its values are, by inference, not the registers' (S1R 5.3).
- The probe gains eight markers (about 2 ms of UART each at 115,200 baud [arithmetic]), one FAIL path (S1 "bridge
  reset"), five isr_a samples and one seam function; the worst case (SPEC 6, about 4.9 s) grows by under 0.05 s. Under
  A1.11 (a), DISABLE also runs on the post-notify FAILs before S8, and S8 makes one more configuration write and
  readback before sizing (L11's cmd0 token).
- If S1b passes, P3 builds on A1.2 as a rule of its driver (R-USBP-RCRESET). If an SError is pending, A1.7 says by
  which checkpoint; if a read stalls, its marker names it.


QUESTIONS FOR FRANCESCO (docs/gate4/domande.txt, in Italian) - ANSWERED 2026-11-23 (docs/gate4/risposte.txt)
---------------------------------------------------------------------------------------------------------------
D-B1 A1.11, (a) or (b): "a: spegni sempre (Recommended)". D1 ratify A1 and the spec's revision 5 (and the S1b sheet),
with what is given up: "a: ratifico (Recommended)". D2 the rpi-eeprom subject, widen ADR-0088 S3 or not: "a: no
(Recommended)" (ADR-0088 unchanged; Context 8 stays not a premise). D3 the form of the corrective: "a: R0567 torna al
Gate 1 (Recommended)" (R0567 itself, frozen only after S1b).


THE SESSION'S OWN POINTS PUT TO THE BLIND GATE 2 (kept as the record; attempt 3 PASS WITH CONDITIONS, applied)
-------------------------------------------------------------------------------------------------------------
- Departures from the coordinator's first brief, kept, each with its reason above: the line name "rc released" (A1.4);
  isr_a also on L1, L3 and L4 (A1.7); the t_us tokens, now with a DSB and one seam function (A1.8); S1's release guard
  and its FAIL path (A1.3).
- K36 departs from REV C-1's example ("S3's mask widened to 0x3"): rmw(SW_INIT_1, 0x3, 0) writes bit 1 as 0 and would
  not violate A1.2 (ii); the mutant must SET bit 1 to be killed by the rule's second half, so K36 writes 0x3/0x2.
- U-Boot's BCM2711 binding is at :858-862 (REV B-2 gave :857-861; :857 is blank, the closing brace at :862).
- A1.11 (a)'s LD before S8 reuses why=caplen (literally clause (ii); REV attempt 2 C-1 concurs) or why=link (clause (i)).
- A1.11 (a.2) adds one L11 token, cmd0=<w/r>, so that the pre-sizing write is read back like every other write (D5.2);
  a readback with bits 1-2 set is printed, not a FAIL; the reader shows it as an INFO row.
- (a.2) writes the whole dword 0 [CONV], beyond Linux's decode-only clear (A1.11).
- D-B1 bundles (a.1) and (a.2), as the coordinator directed; he can separate them through D1 (b) (domande.txt says so;
  REV attempt 3 N-9).
- Circle: every line cited was checked for its preprocessor branch (a1_response_2.txt, B-1); the BCM2711 witnesses are
  RASPPI == 4 or unconditional; :795-800 and :728-731 are consult-only corroboration, not BCM2711 witnesses of a fact
  the probe builds on.
