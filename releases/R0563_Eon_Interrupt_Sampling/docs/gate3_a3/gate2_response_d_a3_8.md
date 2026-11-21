R0563 - response to the blind Gate 2 review of D-A3.8 (revision 1 -> revision 2)
=================================================================================

Date: 2026-11-21. Model in force: Opus 5.5 (claude-opus-5-5), a subagent of the main session. Review answered:
gate2_d_a3_8_blind_review_1.md (BLOCKED; B-1, B-2, C-1..C-8, N-1..N-3), recorded verbatim. Revision 1 of the addendum and the questions
is at 29cf784f; revision 2 is the commit that carries this file. Every finding is addressed; none is declined.
Names: AD = adr0023_a3_addendum_d_a3_8.md (revision 2); DQ = domande_a3_8.md (revision 2); EV = evidence/d_a3_8_rev2_identity_checks.txt
(new: host builds made for this response); INV = evidence/investigation/ (new: the investigation's outputs, committed).
Bounds: nothing was run on the board; src/ and reference/ untouched; no ratified text edited (the annotations of AD item 2 are Gate 3 work,
after ratification). The ROM was read in place; no ROM or ADF bytes, no pixels, in anything committed.

BLOCKING

B-1  Annotation targets mis-cited; spec_rev2.md:46 contradicted and not named.
     AD item 2 (a) now names the three annotations exactly: docs/adr/0023-interrupt-backbone.md:716 (A2.5), :812 (A2.10), :1100 (A3.6
     item 6); "twice on A2.10" is gone. AD item 2 (b) places "the one derivation" at spec_rev2.md:27 (section 1's table) and annotates :46
     too. AD item 1 now states the contradiction outright: spec_rev2.md:46, under the heading at :44 ("both trees"), prescribes the split in
     both trees, and :27 calls ipl_level_of the derivation "used by derive_ipl and by am_chipset_ipl_at"; D-A3.8 contradicts both for the
     new machine, the Reference still follows them. spec_rev2.txt is an identical twin of spec_rev2.md (cmp), so both are annotated.

B-2  "Byte for byte, so no further boot" overstated.
     Rewritten as the reviewer's weaker true claim, and made a gate:
     - AD item 6, "THE IDENTITY CHECK, MANDATORY at the Gate 3 commit and again at the freeze commit": a clean clone built with the research
       recipe's configuration and name (F, r0563v2a-f, spooky_town_fixed.adf) must give a kernel8.img cmp-identical to 3eb38e99...; src/
       differs from 7e87c2d9 only in comments (checked comment-blind). A failing cmp means nothing freezes on x1's reading.
     - Why it holds, measured, not assumed (EV section 1 and 5): no __LINE__/__FILE__/__DATE__/__TIME__/__COUNTER__ and no assert() in
       src/ or include/; 7e87c2d9 with both comments rewritten (15 insertions, 13 deletions in am_chipset.c) rebuilt cmp-IDENTICAL to
       3eb38e99. And the build of 7e87c2d9 itself reproduces 3eb38e99 (EV section 2).
     - The name (AD item 6, "The release name"; EV sections 1-4): AMINDS_IMAGE_NAME enters only as a string literal (add_compile_definitions,
       src/hal/rpi4/CMakeLists.txt:472-475), used by the banner (main.c:3512) and a probe banner (substrate_probe.c:597). Built both ways:
       r0563a3-f gives 9582470f... (the investigation's img-v2a), 6 bytes from 3eb38e99 (five of the name, one string address in
       kernel_main), every section at the same address and size, 1,353 of 1,353 functions identical normalised (R0564's image_compare.py),
       check_cck_structure SC1 PASS between them. So the name cannot alter code layout; in general it moves .rodata's contents and .data's
       start, and .bss (4,096-aligned, 756 bytes of headroom) does not move. The shipped image (r0563a3-f, Wb13_1.adf) relates as R0564's
       did: only boot.S's hang differs normalised (__bss_start's literal 8 bytes lower), every .bss symbol, g_machine included, at the same
       address. Both comparisons are recorded at the freeze; any other difference returns to review.
     - A rebase: AD item 6 and DQ Q1 (a): if main's src/, include/ or src/hal/ changes before R0563 merges, the identity no longer holds and
       rule L must be re-read on the board before the freeze. Today main is unchanged there since b44ecff7 (EV section 6).
     - The B12 value: AD item 6 now says the pin moves to the release text's hash computed at Gate 3, not 74aa1697 (7e87c2d9's).
     - AD section C no longer says "the release's src/ and include/ are the research commit's byte for byte"; DQ Q1 (a) says "instruction for
       instruction; only comments change", and names the cmp.

CONDITIONS

C-1  Up to date after the boot. AD status paragraph: x1 sat and read, condition C MET, the addendum now put to him; "Confidence MEDIUM ...
     the research boot is what raises or refutes it" replaced by the readings table (R0564 two boots, A3, V2a) and his words "nessun
     rallentamento né crepitio" (boots 1 and x1, sitting_notes.md). AD section C records x1 in full (image, sha256, log, banner, branch
     f03f8b28 with 7e87c2d9's src/, 76 windows, 0 fail, t = 10 -2,545 / 47 late, t = 120 -4,388 / 71 late, throttled 0) and marks revision
     1's Q3 and Q4 moot. DQ records them as moot.

C-2  What section 7.2 rests on. AD item 5 is rewritten in two lists. ESTABLISHED: the layout difference and its cause (SC1 FAILS on A3 as
     sat, 456; PASSES on V2a, 2,796 / 540; V0r the reverse, 237, INV hot_function_structure.txt), the host equality, t = 10 -39,498 ->
     -2,545 with that one edit. NOT ESTABLISHED: the processor mechanism (board_investigation.md:55, sections 5 and 8), and anything beyond
     one boot plus a correlation over six images; the t = 120 residual unattributed. Placed on the ADR-0041 A1 / R0559 F1 precedent
     (check_audio_loop_split.sh:6-13), with the one difference named (F1 edited no ratified text, ADR-0041:413; D-A3.8 does). The source
     comment that replaces the research comment is drafted in AD item 5 and says the same, including "WHY ... is NOT established; the
     reading is one board boot". DQ's summary says it in Italian.

C-3  The t = 120 residual. AD item 7 (Consequences): t = 120 1,528 us of the 2,140 us room used, 612 us left; t = 10 287 of 2,742, 2,455
     left; the same image booted twice differed by 246 us at t = 120 (board_investigation.md:77-78), the residual about six times that, on
     one boot; cause NOT established, the step loop a candidate the investigation did not separate (section 8, both sentences quoted).
     R-IPL-STAMPS: the row's amendment text is given in AD item 7 (no longer "unchanged"), with an added trigger; the state-file edit is
     Gate 3's (AD item 6). The sitting notes' attribution sentence is corrected in place, with a "Fixed, not worked around" note
     (sitting_notes.md, "The research boot x1"); the same paragraph now says the processor mechanism is not established.

C-4  The verify wiring, specified (AD item 4 (a)-(h)): (a) BASE_COMMIT pinned (821139e15a58...), the control built with R0564's control
     recipe from a clean clone outside every work tree and asserted byte-identical to BASE_SAT 357b3311... as build_r0563_v2a_image.sh
     does (:30, :78-80), else exit 2; (b) the candidate = verify's own tree, release recipe's F Spooky image, the three configure lines
     asserted (build_r0563_v2a_image.sh:59); (c) the compiler's version line asserted, else exit 2; (d) no ROM, no toolchain, a failed
     clone: exit 2, never skipped (check_audio_loop_split.sh:44-45); (e) SC1, SC2, SC3 information, no SC0; (f) --selftest plus (2) the
     mutant, A3's wrapper restored in a scratch copy, must FAIL SC1, vacuous edit exit 3 (as check_audio_loop_split.sh:38-42; already
     shown by hand, evidence/v2a_research_host_and_image.txt section 4); (g) ctest beside :4084-4085 and verify beside :4958-4959; (h) the
     base moves only by a commit that records a board rule-L reading on Spooky Town of the new base's F image, both pins together; a
     legitimate change that fails SC1/SC2 either restores the structure or brings its own reading; never moved to make verify pass. Line
     numbers are this commit's: the header notes added by this revision moved check_cck_structure.sh's usage and exits to :36-37 and
     :124-125, board_investigation.md's quoted lines to :55 and :77-78, and build_r0563_v2a_image.sh's to :30, :59, :78-80 (the
     review cited the files before it).
     DQ Q2 is rewritten to match: (a) the pinned commit with the sat sha asserted, (b) a committed fingerprint, both
     moved only with a reading.

C-5  The text check. AD item 3 states the five substitutions S1-S5 as whole statements (the signature, the INTEN gate, "return 0u;", the
     pending mask, "return level;"), each required to occur exactly once, in the manner of declared() (check_ipl_text.sh:53-71); notes that
     intena occurs twice and intreq once, so no bare identifier is substituted; adds the Reference's exact wrapper text and a comment-blind
     signature test for the return type. Prototyped outside the release's script (EV section 7, the prototype listed there): PASS on
     7e87c2d9, FAIL on the mutant, FAIL on A3 as sat. The mutant is A3-7 in mutate_ipl_write_latency.sh, outside ctest (CMakeLists.txt:2571),
     check_ipl_text.sh run from its own path inside each scratch tree, killers printed as measured; recorded in evidence/mutants_final.txt.

C-6  Boots 5-7's board Oracle rows. Put to Francesco as DQ Q3: (a) they still count, with the argument (host output equal to A3's on all
     five titles; a C text of identical semantics, only code layout differs; the derive_ipl text that returns is main's, board-tested in
     every release up to R0564; the board Oracle compares the board's output with the PC's, which did not change) and its limit said
     plainly (an argument, not a board measurement of the new code); (b) a new H row on Workbench 1.3 (at least 3,100 fields) with the
     release code's H image. Recommended (a).

C-7  The investigation's evidence is committed: INV holds all twelve output files of /home/francesco/aminds-build/r0563-a3-invest/evidence/
     (the five the review names, plus all_spooky_boots, board_windows_f1_base_a2_a3, c0p_base_vs_a2, cck_function_regions_base_vs_a3,
     cck_function_audio_regions_base_vs_a3, hot_function_structure_history, v2a_equals_a3_host), copied unchanged, with SHA256SUMS.txt.
     Each was read before committing: counts, hashes, board status-line figures, log paths and disassembly of the project's own code; no
     ROM or ADF bytes, no pixels; none was left out. The tools and scratch trees stay uncommitted. board_investigation.md:5-7 rewritten
     with a dated note ("This file is not committed" was false; where the evidence now lives). check_cck_structure.sh's header: the .txt
     citations are now .md, evidence/cck_structure_check.txt (never existed) replaced by evidence/v2a_research_host_and_image.txt section 4,
     with a dated note; build_r0563_v2a_image.sh:6 carried the same stale run_sheet_v2a.txt and is fixed too (comments only; the
     selftest still PASSES).

C-8  Alternatives. AD item 8 lists (A) accept A3's reading, (B) hold R0563 (both Q1 (b)), (C) compiler attributes or flags on the wrapper
     (untested, as compiler-dependent, less transparent, needs its own boot; not proposed), (D) re-cut the Reference's patch to main's text
     (rejected by D-A3.7), (E) V2b (rejected in board_investigation.md section 7, ADR-0041 A1 D5 O5; not needed).

NOTES

N-1  AD item 6, last bullet, and "What the host shows": full verify was not run on V2a; Gate 3 runs it on its commit; B12 and CS7 are the
     failures expected on 7e87c2d9, and any other failure returns the release to review.
N-2  AD item 6 now lists: the annotations of item 2 (ADR :716, :812, :1100; spec_rev2 .md and .txt :27, :46); the comment sweep
     (am_chipset.c :222-224 and :247-258 with the replacement texts given in item 5; check_ipl_text.sh:4-6 and its header :4-12;
     c6_attrib.py:60-61); check_cck_structure.sh's "NOT WIRED" paragraph; the mandatory cmp and the name and shipped-image comparisons;
     C-6's record; the state file's R0563 row and R-IPL-STAMPS.
N-3  AD item 6, first bullet: taking 7e87c2d9's statements literally, instead of rewriting them at Gate 3, is what keeps the image the one
     sat at x1; a rewritten statement is a new image and needs its own boot.

Files of this revision (all under releases/R0563_Eon_Interrupt_Sampling/):
  docs/gate3_a3/adr0023_a3_addendum_d_a3_8.md         revision 2
  docs/gate3_a3/domande_a3_8.md                       revision 2 (Q1, Q2 revised; Q3 new; revision 1's Q3, Q4 moot)
  docs/gate3_a3/gate2_d_a3_8_blind_review_1.md       the review, verbatim
  docs/gate3_a3/gate2_response_d_a3_8.md             this file
  docs/gate3_a3/evidence/d_a3_8_rev2_identity_checks.txt   new (B-2, C-5, N-3)
  docs/gate3_a3/evidence/investigation/               new (C-7): 12 files and SHA256SUMS.txt
  docs/gate3_a3/board_investigation.md                header (C-7)
  docs/gate3_a3/sitting_notes.md                      x1's reading paragraph (C-3)
  tests/target/check_cck_structure.sh                 header comments (C-7)
  tests/target/build_r0563_v2a_image.sh               one header comment (C-7)
