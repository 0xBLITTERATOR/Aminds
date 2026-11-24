R0567 - NATIVE USB INPUT, P2: THE BOARD PROBE (PCIe, the VL805's firmware, the xHCI)
=====================================================================================

Status (2026-11-24): FROZEN 2026-11-24. Sitting S1b PASSED (S1 VERDICT PASS on r0567_s1b_usbprobe.log; his words "desktop sì; puntatore sì"; docs/gate4/s1b_record.txt),
Gate 4 read AT-1..AT-9 all met (docs/gate4_record.txt), and Francesco decided the freeze: "a: congela e unisci (Recommended)" (docs/gate5_freeze.txt, with
the identity, the register and what is not read on the board). Merged to main; the shipped image stays kernel8-r0569-shipped.img; no tag, no Reference change.
Next: P3, R0568. (2026-11-24: the status below said sitting S1b was next, true only until it sat. Fixed, not worked around.)
Before it: Status (2026-11-23, later): GATE 3 ON THE CORRECTIVE DONE at the host layer (Opus 5.5, the gate-new-mechanism-implementation
subagent; docs/gate3_a1_record.txt, docs/gate3_a1/). main (53266ccb, R0569 FROZEN) merged in at 4356dd04; the code commit 1b35b5ad
(S0 reads SW_INIT_1 alone, the release guarded, S1r after it, isr_a on L1-L4, S5's Command-half check, DISABLE from the first notify,
S8's pre-sizing Command write, usbp_hw_now_sync; the fake, 51 T-SEQ scenarios, the reader, K29-K38). Every host row passes: tests first
(failing on the pre-change units); T-SEQ 51, T-READ 83, T-ENC, T-MBOX, T-MMU, T-STRUCT, T-REF; 43 of 43 mutants killed; AT-2 identity
PASS with F = kernel8-r0569-shipped.img (daf1645b); check_cck_structure: PASS; the 64 directory-sweep checks; the full verify on a
clean clone of 1b35b5ad, VERIFY_EXIT=0, 34,772 PASS, at the first attempt. The S1b probe image kernel8-r0567-s1b-usbprobe.img (sha256
fb4d227e...) is in /home/francesco/aminds-build/r0567-images/kernel8-r0567-s1b-usbprobe/ (not the delivery directory), the run sheet
docs/gate3/run_sheet_s1b.txt. Next: sitting S1b, his alone; then Gate 4; then Gate 5, a separate step. The pre-existing F-1
(tests/check_den_worker.sh W9-4 on the shipped image itself) is carried, unchanged. (2026-11-23: this status said Gate 3 on the
corrective was next, true only until it ran. Fixed, not worked around.)
Before it: Status (2026-11-23, after S1): GATE 1 REOPENED BY ADR-0089 AMENDMENT A1, as R0563 returned to Gate 1 with ADR-0023 A3.
Sitting S1 FAILED (docs/gate4/s1_record.txt: S1 VERDICT FAIL, RESULT FAIL step=S3 reason=serror, SE). The corrective,
ADR-0089 Amendment A1 (draft 4) and the spec's revision 5 (delta draft 4), passed the blind Gate 2 at attempt 3 with
conditions, all applied (docs/gate4/a1_blind_review_1..3.md, a1_response_1..3.txt). His answers, as received
(docs/gate4/risposte.txt, to docs/gate4/domande.txt): D-B1 "a: spegni sempre (Recommended)"; D1 "a: ratifico
(Recommended)"; D2 "a: no (Recommended)"; D3 "a: R0567 torna al Gate 1 (Recommended)". So Amendment A1 is RATIFIED
2026-11-23 with A1.11 option (a), placed in docs/adr/0089-native-usb-board-probe.md with its dated notes; the spec is at
revision 5 (specs/usb_probe.md); the sitting plan carries the S1b sheet (docs/gate1/sitting_plan.md, part S1b: one
boot, log r0567_s1b_usbprobe.log, rollback kernel8-r0569-shipped). R0567 stays one release (D3 a) and freezes only after
S1b. Next: Gate 3 on the corrective (Opus), on main with R0569 frozen merged in, then S1b, his alone.
Before it: Status (2026-11-23): GATE 3 DONE at the host layer (docs/gate3_record.txt; Opus 5.5, the gate-new-mechanism-implementation
subagent, by his Q10 a). ADR-0089 RATIFIED 2026-11-23 ("a: ratifico (D1 a) (Recommended)"; docs/gate0/risposte.md; texts at
3d080566) and placed at docs/adr/0089-native-usb-board-probe.md with the dated notes of its Amends table (AT-1, 70ea5d12). The code
commit is 0e509714 (R); test-script fixes c8b312af. Every host acceptance row passes: the default F, H and bootstrap images
cmp-identical at B and R, F = kernel8-r0565-shipped.img (84efe43b), check_cck_structure PASS against 8d83b210 (AT-2); the probe image
builds and its scans pass, R0567-1..5 fire (AT-3); T-ENC, T-MBOX (AT-4); T-SEQ, 47 scenarios (AT-5); T-MMU (AT-6); T-STRUCT, the
amended frozen checks, 33 of 33 mutants killed, T-READ (AT-7); the full verify on a clean clone of 1654796f, VERIFY_EXIT=0 (AT-8, docs/gate3/verify_record.txt).
The probe image kernel8-r0567-s1-usbprobe.img (sha256 175b3acc...) is in /home/francesco/aminds-build/r0567-images/ (not the
delivery directory) with its run sheet docs/gate3/run_sheet.txt. Next: Gate 4 (Opus) and sitting S1, his alone (AT-9). One
pre-existing finding is carried to the coordinating session: tests/check_den_worker.sh W9-4 fails on the shipped image itself
(docs/gate3/identity_record.txt). (2026-11-23: this status said Gate 2 attempt 3 was applied and the ratification was next, true
until his ratification and Gate 3. Fixed, not worked around.) Before it: Gate 2 attempt 3 (narrow delta, blind, Opus) found B-3 and
B-4 resolved and BLOCKED only on the wording defect B-5, with C-16..C-21 and N-9..N-13 (docs/gate2/blind_review_3.md); all applied in revision 4, no design
change (docs/gate2/response_3.md); next the coordinator's mechanical check of the changed lines (no further blind
attempt), then his ratification, BEFORE ANY CODE. (2026-11-23: this status said attempt 2 was applied and a delta check
was next, true until attempt 3. Fixed, not worked around.) Before it: Gate 2 attempt 2 (targeted, blind, Opus) BLOCKED
on B-3 and B-4 with C-7..C-15 and N-1..N-8
(docs/gate2/blind_review_2.md); every finding applied in ADR-0089 revision 3 (docs/adr_0089_draft.md), the spec
revision 3 (specs/usb_probe.md), the sitting plan and his sheet (docs/gate1/); dispositions docs/gate2/response_2.md.
Attempt 1 (BLOCKED on B-1, B-2) was applied in revision 2 (docs/gate2/response_1.md). Next: a narrow blind delta check
on B-3 and B-4 on Opus, then his ratification, BEFORE ANY CODE.
(2026-11-23: this status said attempt 1 was applied and a narrow re-review was next, true until attempt 2. Fixed, not
worked around.)
(2026-11-23: this status said "Gate 1 DONE ... Next: the blind Gate 2", true until Gate 2 attempt 1. Fixed, not
worked around.) Branch
r0567-gate0 from origin/main 3e8e0856. No src/ change; nothing built; nothing on the board.
(2026-11-23: this status said "DRAFT. Gate 0 DONE ... one question for Francesco (D1)", true until Gate 1. D1 is
answered (a) by the coordinating session under his "ok avvia automaticamente e non chiedermi conferma", recorded in
ADR-0089 D4 as the session's choice that he ratifies with the ADR and may change. Fixed, not worked around.)

Milestone. Native USB Input (NATIVE_USB_INPUT_MILESTONE_STATE.md), P2 of six (Roadmap v2.3 §9B). Release numbers are
one sequence across Native USB Input and SIMD Paths; R0566 is P1.

Model. Decided once at Gate 0 (rule 10): Opus at Gates 2, 3 and 4 (his Q10 a; rule 13), Gate 2 blind through
gate-architecture-review; Sonnet at Gates 0, 1 and 5. Gates 0 and 1 ran on Opus 5.5, the session in force: recorded
deviations (rule 14; CLAUDE.md, "Model changes are never a reason to stop").

WHAT OPENS IT
- Roadmap v2.3 §9B, P2's row (Aminds_Strategic_Roadmap_v2.3.md:398), approved by him 2026-11-22 ("a: approvo
  (Recommended)"; N1-N7 "a: tutte raccomandate (Recommended)").
- R0566 (P1) FROZEN 2026-11-23 and merged to main (09a66ad7; merged into r0567-gate0 at revision 2): ADR-0088 (the source ruling) and
  ADR-0034 A2 RATIFIED 2026-11-22; A2.4 names P2's two companion texts (ADR-0084 D3.5, the notify; the memory map, "a
  new ADR or an amendment, is P2's Gate 0's"). Gate 0 chose a new ADR, ADR-0089.
- His instruction, verbatim: "ok avvia automaticamente e non chiedermi conferma". Ratifications of new ADR text and
  the board sitting remain his.

SCOPE (ADR-0089; specs/usb_probe.md)
1. ADR-0089: the PCIe path (D5), the HAL units (D1), the option (D2), the probe image's memory map (D3), the DMA memory
   (D4: cacheable, explicitly maintained, the session's choice (a); (b) rejected with its reason), the inbound window
   4 GiB (D5.3, the session's choice at revision 2), the notify with its configuration-space evidence rule (D6.2, the
   session's choice), the stop-and-disable (D8.4, the session's choice), and the
   amendment of ADR-0084 D3.5 (D6), the xHCI reads and the round trip (D7), failure reporting (D8), the sitting (D9);
   the hypothesis register H1-H17 with a board check each; the conventions table. Amends ADR-0084 D3.5; annotates
   ADR-0074 D4.5 (R-SMP-MAPCOUPLE), ADR-0034 A2.4, ADR-0088 S3 and its Register; ADR-0008 and ADR-0057 not amended.
2. The probe, behind AMINDS_USB_PROBE (OFF by default; needs AMINDS_FLIP_CORE and AMINDS_KICKSTART_ROM; refusals
   R0567-1..5): mmu.c's two Device descriptors (g_level2_top[490], g_level1[24]) in the probe image only;
   src/hal/rpi4/pcie_rpi4.{c,h}, usb_probe.{c,h}, usb_probe_hw.h (new); am_fb_rpi4_probe_property (one new mailbox
   function); one call in kernel_main after the secondary release and before marker 5; the sequence S0-S13 (spec 6)
   on core 0, printed as the [USBP] lines of spec 7; nothing unmasked; core 3 untouched (P3's).
3. Host proofs: T-ENC, T-MBOX, T-SEQ (a scripted, non-coherent fake controller), T-MMU, T-READ, T-ID (the byte-identity
   of the F, H and bootstrap images, R0566's method), T-REF, T-STRUCT, the frozen checks amended where they live (a
   twelfth layer in tests/r0542_frozen_view.py for mmu.c, main.c and the board CMakeLists, through which
   check_smp_release.sh R8 and check_smp_barrier.sh B12 read; check_cores_default.sh CD1; check_flip_mbox.sh M1, M2, M3
   and a new M9), the mutants K1-K28.
4. Sitting S1: one boot of the probe image (docs/gate1/sitting_plan.md); read by
   tests/target/read_s1.py (spec 8).

OUT OF SCOPE
- Core 3's worker, the hub, the TT, any device enumeration (P3); the virtual wire, HID, the LED (P4, P5); the default
  switch (P6).
- Interrupts: USBCMD.INTE = 0, IMAN.IE = 0, no GIC, nothing unmasked (G-GIC stays trigger-only; R-SMP-ASYNC does not
  fire). Port power, port reset, the BIOS/OS handoff: read only.
- Re-initialising the VL805 at runtime (R-USB-REINIT). The SoC's own xHCI on USB-C (R-USB-INTXHCI).
- src/machine/, include/aminds/, reference/, the Oracle; moving MMU_DEVICE_BASE (R-MMU-LOWPERI records the
  pre-existing fact instead); mmu.h, link.ld, boot.S, the smp_* files.

DEPENDENCIES (docs/gate0_research.md §3; spec 1)
- Singleton (new architecture). Gate 3 starts on main AFTER R0566's merge (rule 4). Declared regions: spec 1. Overlaps
  with R0566 (the syntax check, root CMakeLists.txt, the state file, CLAUDE.md) resolved by serial integration; with
  R0561 (held) disjoint in every source region, the root CMakeLists.txt's append-only insertion points and CLAUDE.md's
  status line aside. R0567 adds a twelfth layer to tests/r0542_frozen_view.py; R0561, if rebased after R0567, re-cuts
  nothing there (it edits no src/hal/rpi4 file).

GATES
| Gate | state | model | record |
| 0 research | DONE 2026-11-23 | Opus 5.5 (rule-14 deviation) | docs/gate0_research.md, docs/gate0/ |
| 1 specification | DONE 2026-11-23 | Opus 5.5 (rule-14 deviation) | docs/adr_0089_draft.md, specs/usb_probe.md, docs/gate1/ |
| 2 blind review, ratification | PASSED at 3d080566 (three blind attempts, the mechanical check); RATIFIED 2026-11-23 | Opus (gate-architecture-review) | docs/gate2/, docs/gate0/risposte.md |
| 3 tests and implementation | DONE 2026-11-23 (host layer; R = 0e509714) | Opus 5.5 (gate-new-mechanism-implementation) | docs/gate3_record.txt, docs/gate3/ |
| 4 acceptance (host + S1) | S1 FAILED 2026-11-23 (RESULT FAIL step=S3 reason=serror) | Opus; the sitting is his | docs/gate4/s1_record.txt, s1_hang_investigation.txt |
| 1 reopened by ADR-0089 Amendment A1 | DONE 2026-11-23: A1 drafted (drafts 1-4), blind Gate 2 attempts 1-3 (attempt 3 PASS WITH CONDITIONS, applied), RATIFIED 2026-11-23 (D1 a, D-B1 a, D2 a, D3 a); placed with the spec's revision 5 and the S1b sheet | Opus 5.5 (rule-14 deviation) | docs/adr_0089_a1_draft.txt, specs/usb_probe_rev5_delta.txt, docs/gate4/, docs/adr/0089-native-usb-board-probe.md (AMENDMENT A1) |
| 3 on the corrective | DONE 2026-11-23 (host layer; code 1b35b5ad on main 53266ccb merged at 4356dd04; verify VERIFY_EXIT=0) | Opus 5.5 (gate-new-mechanism-implementation) | docs/gate3_a1_record.txt, docs/gate3_a1/, docs/gate3/run_sheet_s1b.txt |
| 4 acceptance (host + S1b) | DONE 2026-11-24: S1b PASS ("desktop sì; puntatore sì"), AT-1..AT-9 met | Sonnet 5.5 collated (rule-14 deviation); the sitting his | docs/gate4_record.txt, docs/gate4/s1b_record.txt, s1b_reader_output.txt |
| 5 freeze | FROZEN 2026-11-24 ("a: congela e unisci (Recommended)") | Sonnet 5.5 | docs/gate5_freeze.txt |

ACCEPTANCE (final at Gate 1; spec 13)
- AT-1 ADR-0089 RATIFIED after a blind Gate 2, before any code (D4's (a) or his change of it).
- AT-1b ADR-0089 Amendment A1 RATIFIED after a blind Gate 2, before any code of the corrective (spec revision 5, A25;
  met 2026-11-23: docs/gate4/risposte.txt).
- AT-2 With AMINDS_USB_PROBE=OFF, the F, H and bootstrap images are cmp-identical to the base (kernel8.img and ELF);
  for the corrective (revision 5, A1.12) B is main with R0569 merged (d8918716 or later) and F's kernel8.img equals
  kernel8-r0569-shipped.img (sha256 daf1645b...) built by R0569's recipe (name r0569-f);
  the F image reads SAME STRUCTURE in check_cck_structure.sh against its base 8d83b210 (836a7801), implied by AT-2's
  construction, Gate 3 reading the line "check_cck_structure: PASS" itself (--verify is report-only; spec 10.5b);
  and no default ELF holds a probe symbol (T-ID). (Gate 2 attempt 2 C-14.)
- AT-3 The probe image builds; R0567-1..R0567-5 fire with their messages (T-REF); the boot-image check and the two
  worker scans pass on the probe ELF.
- AT-4 T-ENC and T-MBOX pass.
- AT-5 T-SEQ passes: every scenario prints its designed lines and stops or continues as designed; no protocol
  violation recorded by the fake.
- AT-6 T-MMU passes: the tables differ from the option-off build in exactly the two descriptors (0x0060_0000_FD40_0421,
  0x0060_0006_0000_0421); R-SMP-MAPCOUPLE's entries unchanged.
- AT-7 T-STRUCT; the amended frozen checks and the still-holding ones (spec 10); every mutant killed; T-READ.
- AT-8 The full verify, VERIFY_EXIT=0, on a fresh clean clone of the code commit.
- AT-9 (revision 5) S1b (his): read_s1.py on r0567_s1b_usbprobe.log, given his report (--desktop, --pointer), prints
  "S1 VERDICT PASS" (as revision 4 lists, and L2 and L3r printed); and his words: Workbench 1.3 at the desktop, the
  pointer moving with the mouse. An INVALID verdict is repeated once and is not a reading. Every hypothesis row
  recorded CONFIRMED, REFUTED or NOT-REACHED. S1 (2026-11-23, r0567_s1_p2_usbprobe.log) read FAIL
  (docs/gate4/s1_record.txt); that reading stands as S1's record. A FAIL at S1b is the probe's answer: it is recorded
  and goes back to him (Roadmap v2.3 §9B, Contingency). Revision 4's AT-9, the text S1 ran, follows:
- AT-9 (revision 4) S1 (his): read_s1.py, given his report, prints "S1 VERDICT PASS" on r0567_s1_usbprobe.log, and his words:
  Workbench 1.3 at the desktop, the pointer moving. An INVALID boot (spec 8) is repeated once and is not a reading. Every hypothesis row recorded CONFIRMED, REFUTED or NOT-REACHED. A FAIL at S1 is not a
  failed release document: it is the probe's answer; the release records it and a corrective release follows
  (Roadmap §9B, Contingency).

ROLLBACK
Revert R0567's merge. The default images are unchanged by construction (AT-2).

REGISTER
- R-SMP-MAPCOUPLE (SIMD Paths'): FIRES (P2 edits mmu.c); re-checked mechanically (T-MMU), nothing it protects moves
  under D4 (a); stays open for the next mmu.c edit.
- R-MMU-LOWPERI (new, ADR-0089 Register): 0xFC00_0000..0xFDFF_FFFF, main peripherals in Low Peripheral mode (BCM2711
  §1.2.2), is mapped Normal cacheable in every image (mmu.c, R0374; MMU_DEVICE_BASE 0xFE000000); no driver uses it
  today; P2 maps only the PCIe block's 2 MiB Device in the probe image. Owner: P6 or the first release that uses
  another peripheral below 0xFE000000. Trigger: that release's Gate 0.
- ADR-0089 H1-H17 and ADR-0088's two board rows (HCIVERSION; the header layout): owned by S1, closed by its reading.
- ADR-0088's row "the mailbox wiki's pin": DISCHARGED at Gate 0 (73641bb3, blob 5b80b6a8, sha256 1197d7f5...,
  equal to R0440's copy); the annotation is ADR-0089 Amends row 4.
- R-USBP-FWEVID (new, ADR-0089 revision 2): the controller is read only with configuration-space evidence of its
  firmware; if w50 gives none, S1 ends at S7 (the accepted cost, declared in the sitting plan).
- R-USB-REINIT, R-USB-INTXHCI, R-USB-DATASHEET: unchanged.

NEXT (2026-11-23, Gate 1 reopened by A1)
1. Gate 3 on the corrective (Opus; spec 14, the corrective's order): merge main (R0569 FROZEN, 53266ccb or later);
   tests first; the units; build_identity_r0567.sh amended (F = kernel8-r0569-shipped.img); the full verify on a clean
   clone; the S1b probe image (banner r0567-s1b-usbprobe) and its run sheet docs/gate3/run_sheet_s1b.txt.
2. S1b, his alone (docs/gate1/sitting_plan.md, part S1b). Then Gate 5 (a separate step).
NEXT (2026-11-23, after Gate 3), kept as it was
1. Gate 4 on Opus: read docs/gate3_record.txt and its evidence; then sitting S1, his alone, by docs/gate3/run_sheet.txt (one boot of
   kernel8-r0567-s1-usbprobe.img, a COPY of the Workbench ADF in the drive), read by tests/target/read_s1.py with his two answers.
2. Gate 5 (Sonnet), a separate step after S1.
The list below is Gate 1's, kept as it was:
1. Gate 2's narrow blind re-review on Opus (gate-architecture-review): ADR-0089 revision 2 and the spec revision 2
   against blind_review_1.md and response_1.md.
2. His ratification (docs/gate1/ratifica.md), updated first if Gate 2 changes a text.
3. DONE 2026-11-23: R0566 merged (09a66ad7), merged into this branch; NATIVE_USB_INPUT_MILESTONE_STATE.md's P2 row
   written. CLAUDE.md item 1 is left to the coordinating session (it names the active state file, not this release).
4. Gate 3 on Opus, on main with R0566 merged (spec 14); the shipped image must read SAME STRUCTURE in
   check_cck_structure.sh against R0565's sat c3 image 8d83b210 (spec 10.5b).
