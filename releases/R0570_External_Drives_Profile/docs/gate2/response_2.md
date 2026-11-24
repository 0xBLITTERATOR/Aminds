R0570 Gate 2 - RESPONSE to the blind review, attempt 2 (narrow; BLOCKED), docs/gate2/blind_review_2.md (commit 882a61c1)

Date: 2026-11-24. Branch r0570-gate0 at 882a61c1.
Model: Opus 5.5 (the session in force; Gate 1 rework, a recorded rule-14 deviation, as revisions 1-2).
Revised to revision 3: docs/adr_0091_draft.txt, specs/external_drives_machine.txt, R0570_External_Drives_Profile.md,
docs/gate0_research.md, docs/gate0_sintesi.txt (the sheet); docs/gate2/risposte.md edited in place; docs/gate2/response_1.md
annotated (N2-5). New: docs/gate2/ratifica.md (the Italian ratification sheet).
No src/ change. No build, no host run (the texts needed none).

======================================================================
BLOCKING
======================================================================

B2-1  The refusal's cite, and the refusal discarded at site A.            APPLIED
  - The cite: ADR-0091 D4.7 and spec 6.1, 6.2 now cite am_bus.c:170-182 (the drive's own refusal, I-1, propagated);
    revision 2's :163-166 hold I-4's equality rule, which has no refusal (said so in place).
  - Site A's loud path at zero per-colour-clock cost, as the review proposes: a refusing recompute reached from
    am_bus_drive_pins_event sets drv_next = cck + 1, so the next enter_one_cck matches and its match-time check
    refuses, within one colour clock (ADR-0091 D4.7; spec 6.2).
  - am_memory.c:746-753's justification ("the entry is total") is amended where it lives at Gate 3 (named in D4.7 and
    spec 6.2): under XD the entry is total except for that refusal, which surfaces at the next colour clock.
  - Site B (am_machine.c:829) and the insert/eject entries propagate directly (stated).
  - Spec 12.6 gains the case: a refusal raised by a recompute at site A surfaces from enter_one_cck within one
    colour clock.

B2-2  D-PBON (b)'s consequences, and DF3's work gate.                       APPLIED
  - Spec 5.5b.2 and ADR-0091 D4.6: at a DF3 boundary whose live SEL3* is high, the bus passes live_sel = 0 and the
    drive calls end_run first (as D5.2's run end on a select rise does in the pins event, am_drive.c:870-872). This
    removes the gap case (am_drive.c:535-547, :409-470): a deselect and reselect inside one write make two runs.
  - The [CONV] is restated with its declared consequences (ADR-0091 D4.6; spec 5.5b.1): (1) the motor latch on a
    timer-made SEL3* fall is late (taken at the next PRB/DDRB/RESET event, on MTRXD* as it is then) or lost (if the
    timer raises SEL3* again first); (2) a timer-made rise during a write ends DF3's run at DF3's next word boundary
    (at most 111 colour clocks while DF3 spins). The gap case no longer exists.
  - Spec 12.5 and ADR-0091 acceptance 3: "does not latch until the next PRB/DDRB/RESET event; latched then on the live
    MTRXD*", the lost-fall case, the run-end case, the gap case (two runs, no gap decoded).
  - Presented to him for confirmation on the ratification sheet (C2-9).

======================================================================
CONDITIONS
======================================================================

C2-1  The identity proof.                                                   APPLIED
  ADR-0091 D3.2, spec 12.1, Release Document scope and acceptance 1: R0566/R0567's differential method by citation
  (releases/R0567_USB_Board_Probe/tests/host/build_identity_r0567.sh's header; releases/R0566_USB_Sources_And_Move/
  tests/host/build_identity_r0566.sh): B = the main commit R0570 is built on at Gate 3, R = R0570's commit; both
  git-archived into one fixed directory outside any repository, the same build paths (AM_BUILD_ID then reads the same
  at B and R, for refexport, refexport_new and the board-hash banner); SOURCE_DATE_EPOCH; comparisons after
  `objcopy --strip-debug -R .note.gnu.build-id` on the host, cmp on the board. "2b1a3c27's" removed.

C2-2  AM_EXT_DRIVES on every unit.                                          APPLIED
  ADR-0091 Scope, D3.3, D3.4, D9; spec 1.2, 1.3; Release Document scope and Native USB dependency: one option and its
  definition block, add_compile_definitions(AM_EXT_DRIVES=1) inside if(AMINDS_EXT_DRIVES), every unit (as AM_CORES,
  src/hal/rpi4/CMakeLists.txt:843-847); the host libraries' definitions PUBLIC (as CMakeLists.txt:77-81, :97-99).
  "One line" replaced everywhere the review lists.

C2-3  twosel counts too much.                                               APPLIED
  ADR-0091 D5.3; spec 7.2, 12.5: counted only when unit u is itself serving and called with deliver = 0; a spinning
  but deselected lower unit is not counted; for DF3, serving uses its live SEL3*.

C2-4  The counters' reader.                                                 APPLIED
  Spec 10.4 (new): refexport_xd's footer line `xd: twosel=<n> pbon_sel3=<n>`, recorded by 12.7; ADR-0091 D4.6 names
  the reader; the board status-line field an obligation carried to P3.

C2-5  12.7's pass conditions.                                               APPLIED
  - "A unit that does not answer ..." restated: the unattached external lines of a profile are selected only in the
    identification burst (ADR-0091 D1.3 (b); spec 12.7; Release Document acceptance 4).
  - The timed host re-measure added to 12.7, under `flock -x /home/francesco/aminds-build/.timing.lock nice -n 19`:
    refexport (base), refexport_xd --machine-profile a500_pal and a500_pal_df1_df3, State of the Art 3,000 fields,
    three runs each, the 2026-11-16 method; recorded, not asserted; R-XD-NUMBERS closes in full.

C2-6  R0561's obligation.                                                   APPLIED
  ADR-0091 Amends (ADR-0022 row); spec 5.2; Release Document dependency: R0561 rewrites am_chipset_disk_drive_pins
  (r0561-gate3 am_chipset.c:3497-3530); the release that lands second carries PB4-PB6 into it and measures the
  exact-copy cost at both new per-run sites, or reads PB3-PB5 from the stored CIA and PB6 exactly; R0561's register
  row annotated at the freeze.

C2-7  E-DT1 and CONV-DT1.                                                   APPLIED
  ADR-0091 Amends, ADR-0061 A3 row: E-DT1 (:1416, :1560) and CONV-DT1 (:1309, :1444, :1566): the licence becomes
  PB0-PB5 through P1-P3, PB6 and PB7 read live; spec 12.10: check_drive_event_closure.sh's header (:14-21) updated.

C2-8  `external` and the perturbation test.                                 APPLIED
  `external` (and the new `unit`) decided HASHED, with sel_pin, after each attached unit's list (ADR-0091 D7.2; spec
  8.2, 8.4); the perturbation test worded "each member that check (1) counts as hashed" (trk and medium excluded by
  name, am_machine.c:63-64).

C2-9  The D-PBON record and the questions.                                  APPLIED
  - docs/gate2/risposte.md edited in place: the question exactly as shown to him (header "DF3 e timer", the question,
    both options with their labels and descriptions, as relayed by the coordinating session), replacing the "not
    relayed" statement (dated note); the two defects recorded: the scope (N2-5) and the consequences not stated (B2-2).
  - ADR-0091: "he chose (b)" and "the evidence on which he chose" restated as "he answered (b) on the question
    recorded in risposte.md" and "the evidence shown to him ... scoped too broadly"; "None open" replaced by the
    ratification of ADR-0091 and the confirmation of D-PBON (b) as restated.
  - docs/gate2/ratifica.md (new, Italian): asks him to ratify ADR-0091 and re-presents D-PBON in full neutral form,
    both options with their costs, (b)'s restated consequences, the claims scoped to the runs.

======================================================================
NOTES
======================================================================

N2-1  APPLIED. Release Document: `--profile` -> `--machine-profile`.
N2-2  APPLIED. Release Document: the hot-loop mitigation cites 12.9, K4 cites 12.7; spec 1.3 cites 12.9.
N2-3  APPLIED. ADR-0091 Context 3: node0111 labels :31-32, inversion :38-39, sequence :17-27; node01AB "Reserved"
      :51 and "Amiga standard" :52. am_machine.h's profile :54-76 (spec 2.1 and gate0_research.md section 1 corrected).
N2-4  APPLIED. ADR-0091 Context 3: disk.h supports node0111's inversion only for the $0000/$FFFF pair (DRT_37422D2S
      0x55555555 equals the $5555 5555 label without inversion); carried to R-XD-525 (the 5.25-inch drives that
      label names).
N2-5  APPLIED. ADR-0091 Context 9 and D4.6, risposte.md, gate0_research.md R-XD-PBON: the "no PBON" claims scoped "in
      these runs (DF0 only, no input)"; response_1.md annotated: the flock was on the invoking command, run.sh.txt
      is the script it ran.
N2-6  APPLIED. Spec 12.10: check_bus_discipline.sh (8)(c)'s pattern (:437) widened to match am_drive_word_boundary_ex(.
N2-7  APPLIED. ADR-0091 Amends: ADR-0080 D3.3 (ext[3] between drive and the padding; am_machine.h:137) and ADR-0068
      D1 (two new process-wide unit taps) annotated.
N2-8  APPLIED. gate0_research.md section 14 G1 option (a) and gate0_sintesi.txt: "ADR-0090" restored inside the
      option as he read it, with a dated note of the renumbering.
N2-9  APPLIED. Spec 6.3: an explicit assertion (a test at every recompute, and a test-only check macro).
N2-10 APPLIED. Spec 4.1: the drive's `unit` identity field, which it passes to the unit-tap callbacks; ADR-0091 D6.3.
N2-11 APPLIED. Spec 4.4 defines one signature, am_drive_word_boundary_ex(drive, chipset, now, deliver, live_sel),
      used by 5.5b.2.
N2-12 APPLIED. ADR-0091 D3.2: the __LINE__/__FILE__/assert() grep covers tools/refexport too (none at d6309254).

======================================================================
NOT CHANGED
======================================================================
Everything the review's "Checks that passed" lists stands.
