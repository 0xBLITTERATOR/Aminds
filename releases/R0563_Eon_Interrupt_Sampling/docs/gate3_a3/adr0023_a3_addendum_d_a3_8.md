ADR-0023 Amendment A3 - ADDENDUM D-A3.8 (DRAFT, PROPOSED; not ratified)
=========================================================================

Status: DRAFT, 2026-11-21. Written for docs/adr/0023-interrupt-backbone.md, after D-A3.7. Nothing here is in force. It is to be put to
Francesco ONLY IF the research boot of V2a confirms the cause (condition C below); if the boot refutes or is inconclusive, this draft is
withdrawn and nothing in ADR-0023 changes. Questions: domande_a3_8.md. Run sheet: run_sheet_v2a.md.

Why. The sitting of 2026-11-21 (sitting_notes.md, boot 1) read rule L failing on Spooky Town on A3's F image: t = 10 lead_min_us -39,498
(late 79), t = 120 -10,525 (late 78); the shipped image reads -2,258 / -2,860 there. The board investigation (board_investigation.md)
found the emulated workload unchanged (section 3: 2 steps in 3.6 M differ in the late stretch), core 0 about 1.5 % slower per field
across the title at equal instructions (section 4), and one difference in the board image that correlates with every late F image since
R0559: the chipset tick enter_one_cck.part.0, which inlines derive_ipl, is laid out differently since A2 split derive_ipl into ipl_level_of
plus a one-line wrapper (section 6; the variants V2a and V0r show it both ways). Confidence in that cause: MEDIUM. The research boot is
what raises or refutes it.


D-A3.8: In the new machine, derive_ipl keeps the base's (pre-A2) text.
-----------------------------------------------------------------------

1. The new machine's derive_ipl is the shipped machine's derive_ipl statement for statement (main's text: the INTEN gate storing 0 and
   returning, the 14-bit scan, the store of the level). It does not call ipl_level_of. ipl_level_of stays, unchanged, for the windowed
   path (am_chipset_ipl_at). The Frozen Reference keeps A2's wrapper (D-A3.7 unchanged): the trees differ here too.

2. A difference between the trees beyond D-A3.1 to D-A3.6. The three A3 annotations that read "The trees differ exactly in D-A3.1 to
   D-A3.6" (on A2.5 and twice on A2.10) are re-annotated "... in D-A3.1 to D-A3.6 and D-A3.8". A2.5 and spec_rev2 section 2 item 1 ("the one
   derivation") are annotated: in the new machine the derivation has two texts, held equal by item 3.

3. check_ipl_text.sh is extended so that the exception is real (today it does not compare derive_ipl at all, so V2a passes it unchanged):
   (1) gains derive_ipl:
     - the Reference's derive_ipl is A2's wrapper, exactly "chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);" (D-A3.7);
     - the new machine's derive_ipl body equals ipl_level_of's body (already held equal in both trees) with exactly these declared
       substitutions, each applied once: the signature; "intena" -> "chipset->intena" and "intreq" -> "chipset->intreq" in the gate and in
       the pending mask; "return 0u;" -> "chipset->ipl = 0u; return;"; "return level;" -> "chipset->ipl = level;". So the second text can
       not drift from the first without failing verify;
     - a fourth declared-lines exception, listed beside the three of D-A3.2 and D-A3.3 (the merge test, the clock read, the store).
   A mutant (derive_ipl's loop bound 14u -> 13u in the new machine only) must FAIL it.

4. The structural check is wired into verify: releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh (the
   investigation's option D, committed on r0563-gate3-a3, not yet wired). In verify it builds the F configuration on Spooky Town from the
   tree and the shipped commit's F control (a clean clone), and requires SC1 (enter_one_cck.part.0 the shipped structure: the masked
   instruction sequence and every internal branch target equal) and SC2 (the hot functions A3 does not change). Without the ROM or the
   board compiler it FAILS (exit 2), as check_audio_loop_split.sh does. It supplements Gate 3's C-6 (equal instruction counts, which passed
   on the late image). When main's shipped image changes, its base moves with it, by commit.

5. Disclosure under Manifest section 7.2 (No Magic). The 14-bit derivation written twice is not a behavioural choice: both texts compute
   the same function of the same two fields, and the host proves the machine equal to A3 (below). Its one reason is measured board
   performance on core 0: the board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined per-colour-clock function differently when
   derive_ipl is a wrapper, and on Spooky Town's period-1 fields the margin is 0.17 % of a field (board_investigation.md section 2). The
   reason is a property of the compiler's heuristics, not of the source's meaning; check_cck_structure.sh is the instrument that says
   when it stops holding (a new compiler, an edit anywhere in the tick). The source carries a comment saying so at derive_ipl.

6. Gate 3 work, if ratified (tests and documents only; src/ and include/ are the research commit's):
   - tests/check_smp_barrier.sh's B12 pin of src/machine/am_chipset.c moves (A3's 7474e9cc... -> 74aa1697... the research text; the previous
     value on its line), and R0563's declared hunk tests/host/declared/src__machine__am_chipset.c.patch is re-cut (CS7);
   - check_ipl_text.sh per item 3, its mutant, and verify's wiring of item 4;
   - the derive_ipl comment's wording may be revised only if the rebuilt F image is then checked byte-identical (cmp) to the sat research
     image 3eb38e99... (am_chipset.c uses no __LINE__; the check is still made, not assumed);
   - C-6's record annotated; the R0563 row of the state file; R-IPL-STAMPS unchanged.


C. The condition. This addendum is put to ratification only if the research boot x1 (kernel8-r0563-x1-f-spooky-v2a.img, sha256
   3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1; log r0563_x1_f_spooky_v2a.log) reads rule L holding in EVERY window
   (lead_min_us >= -5,000 us, t = 10 and t = 120 included). The release's src/ and include/ are then the research commit's byte for byte
   (research-r0563-v2a 7e87c2d9: src tree bb80c3f5..., include tree 9fc1e35c...), so the sat image IS the release's F image on Spooky Town and
   the freeze needs no further boot for rule L.


What the host already shows (evidence/v2a_research_host_and_image.txt):
   - the machine is A3's: the complete AMBAR2 barrier stream (--barrier-groups) byte-identical to A3's C-7 digests on all five titles
     (Spooky Town 18,500, Eon 5,700, Workbench 1.3 6,000, Capricorn One 12,000, State of the Art 12,800), F/S/END lines equal; the
     investigation's work_count over 6,100 fields of Spooky Town byte-identical to A3's;
   - the Oracle at epsilon = 0, serial, on the five titles (oracle_r0563.sh);
   - R0563's host tests (check_ipl_text, T-DIFF, T-EQUIV, both trees' test_ipl_write_latency) PASS;
   - the delivered image: enter_one_cck.part.0 has the shipped image's structure (2,796 instructions, all 540 internal branch targets
     equal), the -g identity holds, T-ID identity PASS; the step loop still differs from the shipped one (215 instructions in changed
     regions: D-A3.4's poll and A2's stamps), which is what a refutation would point at.
