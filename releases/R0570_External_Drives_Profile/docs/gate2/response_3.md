R0570 Gate 2 - RESPONSE to the mechanical check of draft 3 (PASS WITH CONDITIONS), docs/gate2/mechanical_check_3.md (commit 2def9b3b)

Date: 2026-11-24. Branch r0570-gate0 at 2def9b3b. Model: Opus 5.5 (the session in force; a recorded rule-14 deviation).
Edited: docs/adr_0091_draft.txt (revision 3.1), specs/external_drives_machine.txt (revision 3.1), R0570_External_Drives_Profile.md,
docs/gate0_research.md, docs/gate2/risposte.md, docs/gate2/ratifica.md (rewritten, shorter), EXTERNAL_DRIVES_MILESTONE_STATE.md.
Text edits only; no src/ change, no build, no run.

CONDITIONS
C3-1  APPLIED. ADR-0091 D4.6: "the bus passes live_sel = 0 and the drive calls end_run first" (end_run static in
      am_drive.c:480), matching spec 4.4 and 5.5b.2; gate0_research.md's R-XD-PBON row reworded the same way.
C3-2  APPLIED. Spec 12.7 and the Release Document's acceptance 4: the base is refexport_new (the new machine's exporter,
      RX_NEW_MACHINE, as the 2026-11-16 base, experiment_results.txt:38), measured against refexport_xd --machine-profile
      a500_pal and a500_pal_df1_df3; refexport (the Frozen Reference's, CMakeLists.txt:2190-2194) is not the base.
C3-3  APPLIED. ratifica.md: (b) carries "un obbligo più piccolo con R0561", (a) "un obbligo in più con R0561"; section 1
      names the R0561 obligation as part of what the ratification approves. risposte.md: defect 3 added (the question
      shown to him had the same imbalance), with the fair statement.
C3-4  APPLIED. ADR-0091 Context 3: the ungraded and wrong parenthetical on the alternating pattern deleted; the sentence's
      claim (disk.h supports node0111's inversion only for the $0000/$FFFF pair) stands.
C3-5  APPLIED. Spec section 11: "src/hal/ except 1.3's option and its definition block".

NOTES
N3-1  APPLIED. Spec line 1 and ADR line 7 now say revision 3.1 (revision 3 plus this check's conditions).
N3-2  APPLIED. Spec 6.1's call has five arguments: live_sel_u = -1 for DF0-DF2, DF3's live SEL3* for DF3.
N3-3  APPLIED, in every place listed: ADR-0091 D4.6 consequence (1) and acceptance 3; spec 5.5b.1 and 12.5; ratifica.md
      consequence (1); risposte.md defect 2; the R-XD-PBON rows (gate0_research.md, EXTERNAL_DRIVES_MILESTONE_STATE.md);
      the Release Document's scope line. Wording: latched at the next PRB/DDRB write, on MTRXD* as it is then, only if
      the select stored at the last event is high and the live select low then; otherwise lost (a fall pending at a
      RESET; a fall following a timer-made rise).
N3-4  APPLIED. ADR-0091 D7.3 lists external and unit with sel_pin, all hashed, as spec 8.4 does.
N3-5  APPLIED. ratifica.md: the counter shown on the PC at the end of a run, on the board in P3; section 1 names the
      src/hal/rpi4/CMakeLists.txt option block (the definition on every file of the image) and the R0561 obligation.
N3-6  RECORDED AS A P3 OBLIGATION. EXTERNAL_DRIVES_MILESTONE_STATE.md, the P3 ledger row: an XD-ON board image announces
      itself, any `_img_cfg` token placed above src/hal/rpi4/CMakeLists.txt:479 (the warning at :464-467, read). Not R0570's.

ratifica.md re-read as he will see it: Italian; two questions; both options of D-PBON with their costs and R0561's share on
each; claims scoped to the runs; the recommendation marked with its reason; 63 lines.
