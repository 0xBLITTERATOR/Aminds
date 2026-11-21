ADR-0023 Amendment A3 - ADDENDUM D-A3.8, REVISION 2 (PROPOSED; not ratified)
============================================================================

Status: PROPOSED, revision 2, 2026-11-21. Written for docs/adr/0023-interrupt-backbone.md, after D-A3.7. Nothing here is in force until
Francesco ratifies it. Revision 1 (98dda7b5; as .md 66f0e552) received a blind Gate 2 verdict BLOCKED (gate2_d_a3_8_blind_review_1.txt:
B-1, B-2, C-1..C-8, N-1..N-3); gate2_response_d_a3_8.txt maps every finding to the place below that answers it. The research boot x1 has
been sat and read: condition C is MET (section C), so this addendum is now put to him. Questions: domande_a3_8.md (revision 2). Run sheet
of the boot: run_sheet_v2a.md. Sitting record: sitting_notes.md. Model in force for this revision: Opus 5.5 (claude-opus-5-5).

Why. The sitting of 2026-11-21 (sitting_notes.md, boot 1) read rule L failing on Spooky Town on A3's F image. The board investigation
(board_investigation.md) found the emulated workload unchanged (section 3: 2 steps in 3.6 M differ in the late stretch), core 0 about
1.5 % slower per field across the title at equal instructions (section 4), and one difference in the board image that correlates with
every late F image since R0559: the chipset tick enter_one_cck.part.0, which inlines derive_ipl, is laid out differently since A2 split
derive_ipl into ipl_level_of plus a one-line wrapper (section 6; the variants V2a and V0r show it both ways). The research image V2a (A3
with derive_ipl's pre-A2 text) was then sat as boot x1:

  image (Spooky Town, F)                 t = 10 lead_min_us (late)   t = 120 lead_min_us (late)   rule L (lead_min_us >= -5,000 us)
  R0564 shipped, two boots               -2,258 (46) / -2,261 (44)   -2,860 (69) / -3,106         holds
  A3 as sat (boot 1, r0563a3-f)          -39,498 (79)                -10,525 (78)                 FAILS at t = 10 and t = 120
  V2a research (boot x1, r0563v2a-f)     -2,545 (47)                 -4,388 (71)                  HOLDS, 0 of 76 windows fail

  throttled 0 in every status line of both R0563 boots. His words for boots 1 and x1, as received: "nessun rallentamento né crepitio".


D-A3.8: In the new machine, derive_ipl keeps the base's (pre-A2) text.
-----------------------------------------------------------------------

1. The text. The new machine's derive_ipl is the shipped machine's derive_ipl statement for statement (main's text: the INTEN gate
   storing 0 and returning, the 14-bit scan, the store of the level), taken LITERALLY from the research commit research-r0563-v2a
   7e87c2d9 (src/machine/am_chipset.c:259-279 there); only its comments change (item 6). It does not call ipl_level_of. ipl_level_of
   stays, unchanged, for the windowed path (am_chipset_ipl_at). The Frozen Reference keeps A2's wrapper (D-A3.7 unchanged): the trees
   differ here too.
   This CONTRADICTS, for the new machine, the ratified specification of A2: docs/gate1/spec_rev2.md:46 (section 2.2 item 1, under the
   heading at :44, "### 2.2 `am_chipset.c` (both trees; ...)"), which prescribes the split in both trees ("derive_ipl(chipset) =
   chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena)"), and :27 (section 1's table: ipl_level_of is "the one derivation,
   ADR-0023 D3, used by derive_ipl and by am_chipset_ipl_at"). Both are annotated by item 2; the Reference still follows them.

2. The annotations (each added BELOW the ratified text it qualifies; no ratified sentence is rewritten):
   (a) the three A3 annotations that read "The trees differ exactly in D-A3.1 to D-A3.6": docs/adr/0023-interrupt-backbone.md:716 (on
       A2.5), :812 (on A2.10) and :1100 (A3.6 item 6). Each gains: "[Addendum D-A3.8 to Amendment A3, RATIFIED <date> (<his words>).]
       And in D-A3.8: in the new machine derive_ipl keeps main's text instead of A2's wrapper; check_ipl_text.sh holds the two texts of
       the derivation equal."
   (b) docs/gate1/spec_rev2.md:27 and :46, and the same lines of its identical twin spec_rev2.txt: "[D-A3.8] In the new machine
       derive_ipl does not call ipl_level_of: the derivation has two texts, held equal statement for statement by check_ipl_text.sh (1).
       The Frozen Reference keeps the split as written here."

3. The text check (check_ipl_text.sh, (1)) is extended so that the exception is real (today it does not compare derive_ipl at all, so V2a
   passes it unchanged). Bodies are read by body() (comment-stripped, whitespace collapsed; the text starts at the function's name), and the
   substitutions are applied in the manner of declared() (check_ipl_text.sh:53-71): each `old` is a WHOLE STATEMENT (or the signature) that
   must occur EXACTLY ONCE in the body it is applied to, else FAIL.
   - The Reference's derive_ipl body is exactly
       derive_ipl(am_chipset_t *chipset) { chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena); }        (D-A3.7)
   - The new machine's derive_ipl body equals ipl_level_of's body (already held equal in both trees by (1)) with these five substitutions:
       S1  "ipl_level_of(uint16_t intreq, uint16_t intena) {"
             -> "derive_ipl(am_chipset_t *chipset) {"
       S2  "if ((intena & AM_CHIPSET_INT_INTEN) == 0u) {"
             -> "if ((chipset->intena & AM_CHIPSET_INT_INTEN) == 0u) {"
       S3  "return 0u;"
             -> "chipset->ipl = 0u; return;"
       S4  "pending = (uint16_t)(intreq & intena & AM_CHIPSET_INTREQ_MASK);"
             -> "pending = (uint16_t)(chipset->intreq & chipset->intena & AM_CHIPSET_INTREQ_MASK);"
       S5  "return level;"
             -> "chipset->ipl = level;"
     (intena occurs twice in ipl_level_of's body, in the gate and in the mask, and intreq once; S2 and S4 rewrite those statements whole,
     so no bare identifier is substituted.) Everything else (the declarations, the loop and its bound, the table lookup) must be equal
     character for character, so the second text cannot drift from the first without failing verify.
   - The return types lie outside body()'s text: comment-blind, "static void derive_ipl(am_chipset_t *chipset)" occurs exactly once in
     the new machine's am_chipset.c.
   - The script's header lists it as the fourth declared exception, beside the three of D-A3.2 and D-A3.3 (the merge test, the clock read,
     the store).
   Prototyped outside the release's script (evidence/d_a3_8_rev2_identity_checks.txt section 7): PASS on 7e87c2d9; FAIL on A3 as sat
   (baa3af27, the wrapper); FAIL on the mutant below.
   The mutant A3-7: derive_ipl's loop bound 14u -> 13u, the new machine only. It is added to mutate_ipl_write_latency.sh, which runs outside
   ctest (CMakeLists.txt:2571, "The mutants (mutate_ipl_write_latency.sh) ... are Gate 3 runs outside ctest"); in each variant's scratch
   tree check_ipl_text.sh is run from its own path inside that tree (its ROOT is derived from its location), and the mutant must be killed
   by T-TEXT; the behaviour tests' killers are printed as measured, not predicted. Recorded in docs/gate3_a3/evidence/mutants_final.txt.

4. The structural check enters verify: releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh (the investigation's option
   D, committed f03f8b28; today it only compares two given ELFs, :36-37, builds nothing, and exits 2 only when objdump or an ELF is
   missing, :124-125). Gate 3 adds a mode that builds both ELFs and is wired as R0559's check_audio_loop_split.sh is:
   (a) The base is PINNED in the script: BASE_COMMIT = 821139e15a58376e6f80f1e2c9b82de607e77de3 (main when x1's control was built; its
       src/ and include/ are R0564's freeze code, unchanged since b44ecff7: evidence/d_a3_8_rev2_identity_checks.txt section 6), built
       from a clean clone outside every work tree with R0564's control recipe (name r0564-f, disk spooky_town_fixed.adf, the F
       configuration). Its kernel8.img must be byte-identical to BASE_SAT = 357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9,
       R0564's sat F Spooky image (whose rule-L reading is the reference), as build_r0563_v2a_image.sh does (:30, :78-80). Otherwise FAIL,
       exit 2: the base would not be the sat image.
   (b) The candidate is the tree under test (verify's own source tree), built outside it with the release recipe's F image on Spooky Town
       (name r0563a3-f, disk spooky_town_fixed.adf); its configure log must contain "R0546 flip: ON, cut: ON, cal: OFF", "R0542 cores: ON"
       and "R0564 disk menu: ON" (build_r0563_v2a_image.sh:59), else FAIL.
   (c) The compiler: the first line of aarch64-none-elf-gcc --version must be "aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build
       arm-15.86)) 15.2.1 20251203", else FAIL, exit 2: the structure, and the reading it stands for, are this compiler's.
   (d) Without the Kickstart ROM (AMINDS_KICKSTART_ROM, read in place), without the board toolchain, or when a clone fails: FAIL, exit 2,
       never skipped (as check_audio_loop_split.sh:44-45).
   (e) Criteria: SC1 (enter_one_cck.part.0 the base's structure: the masked instruction sequence and every internal branch target equal)
       and SC2 (the hot functions A3 does not change), as today; SC3 printed for information; SC0 does not apply (no delivered image).
   (f) --selftest: the synthetic cases as today, plus (2) the mutant, as R0559's --selftest (2) restores the old guard
       (check_audio_loop_split.sh:38-42): in a scratch copy of the tree, derive_ipl's body replaced by A3's wrapper
       ("chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);"; the edited text must occur exactly once, exit 3 otherwise: a
       vacuous mutant), the F configuration: the check must FAIL at SC1. Shown by hand
       already: A3 as sat fails SC1 with 456 instructions in changed regions (evidence/v2a_research_host_and_image.txt section 4).
   (g) Wiring: ctest tests r0563_cck_structure and r0563_cck_structure_selftest beside R0559's (CMakeLists.txt:4084-4085), and both
       commands, with an echo line, in verify's custom command beside R0559's (:4958-4959).
   (h) The base moves ONLY by a commit that records a board rule-L reading on Spooky Town of the new base's F image (lead_min_us >=
       -5,000 us in every window, read by rule_l_reader.py from his capture, the log named): BASE_COMMIT and BASE_SAT change together in
       that commit. If SC1 or SC2 fails on a later, legitimate change (a new compiler, an edit in the tick, a release that changes the
       shipped image), verify FAILS; that release either restores the structure, or takes its own F Spooky image to the board and, on a
       reading that holds, moves the base to that image. The base is never moved to make verify pass without that reading.
   It supplements Gate 3's C-6 (equal instruction counts, which passed on the late image).

5. Disclosure under Manifest section 7.2 (No Magic). The 14-bit derivation written twice is not a behavioural choice: both texts compute
   the same function of the same two fields (held by item 3), and the host proves the machine equal to A3's (section "What the host
   shows"). Its one reason is a measured board reading. What that reason rests on, stated exactly:
   ESTABLISHED
   - the layout difference and its cause: check_cck_structure.sh FAILS at SC1 on A3 as sat (456 instructions in changed regions) and PASSES
     on V2a (2,796 instructions, all 540 internal branch targets equal) (evidence/v2a_research_host_and_image.txt section 4); in the other
     direction, main plus the split alone (V0r) changes enter_one_cck.part.0 (237 instructions; evidence/investigation/
     hot_function_structure.txt);
   - the machine is unchanged by it: on the host V2a's complete barrier stream equals A3's on all five titles, the Oracle is at epsilon = 0,
     and the investigation's work_count over 6,100 fields of Spooky Town is byte-identical to A3's;
   - with that one edit, Spooky Town's t = 10 went from -39,498 us to -2,545 us and rule L holds in all 76 windows (boot x1).
   NOT ESTABLISHED
   - the processor mechanism: why that layout costs time on the Cortex-A72 (board_investigation.md:55, "the processor mechanism: UNKNOWN";
     sections 5 and 8; the printed counters do not explain it);
   - more than this: the evidence is ONE boot of V2a plus a correlation over six earlier images (board_investigation.md section 1 (d));
     the t = 120 residual (item 7) is not attributed.
   Stated that way it rests where ADR-0041 Amendment A1's rework F1 rests (R0559; releases/R0559_Lazy_Audio/tests/target/
   check_audio_loop_split.sh:6-13): a compiler heuristic that nothing behavioural can see, read on one research boot, guarded by a
   structural check of the board compiler's output. One difference, and the reason this is an addendum: F1 changed no ratified text
   (docs/adr/0041-audio-quiescence-gate.md:413), D-A3.8 does (item 1).
   The source says the same at derive_ipl; the comment that replaces the research comment (Gate 3, item 6; comment text only):
     /*
      * ADR-0023 A3, addendum D-A3.8 (RATIFIED by Francesco <date>, "<his words>"): derive_ipl keeps main's (pre-A2) text, statement for
      * statement, instead of A2's one-line wrapper over ipl_level_of: the same function of the same two fields, written twice ON PURPOSE.
      * The reason is not behaviour. The board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined per-colour-clock function
      * (enter_one_cck.part.0) differently when derive_ipl is the wrapper, and on Spooky Town that layout broke rule L (t = 10: -39,498 us
      * with the wrapper, -2,545 us with this text; R0563 docs/gate3_a3/). WHY that layout costs time on the Cortex-A72 is NOT
      * established; the reading is one board boot. check_ipl_text.sh holds this text equal to ipl_level_of's; check_cck_structure.sh
      * says when the layout stops holding. The Frozen Reference keeps the wrapper (D-A3.7).
      */
   and above ipl_level_of (replacing the A2 sentence at :222-224 of 7e87c2d9, "the body is ipl_level_of ... derive_ipl stores its result
   exactly as before", which is no longer true of the new machine):
     * R0563 (ADR-0023 Amendment A2): the derivation as a function of two values, so that am_chipset_ipl_at applies THE SAME derivation to
     * the values a sample sees. In the Frozen Reference derive_ipl is a one-line wrapper over it; in the new machine derive_ipl carries
     * the same text written out (addendum D-A3.8), held equal by check_ipl_text.sh.

6. Gate 3 work, if ratified:
   - src/ and include/: 7e87c2d9's code, its statements taken literally. Only the two comments of item 5 change (am_chipset.c:222-224 and
     :247-258 of 7e87c2d9). Taking the research text literally, instead of rewriting it at Gate 3, is what keeps the image the one sat at
     x1 (N-3); a rewritten statement is a new image and needs its own boot. Checked: src/ differs from 7e87c2d9 only in comments
     (git diff 7e87c2d9 -- src include, every changed file's comment strip (gcc -fpreprocessed -dD -E -P) equal to 7e87c2d9's).
   - THE IDENTITY CHECK, MANDATORY at the Gate 3 commit and again at the freeze commit: from a clean clone, the research recipe's
     configuration and name (build_r0563_v2a_image.sh's: the F configuration, name r0563v2a-f, disk spooky_town_fixed.adf) must give a
     kernel8.img cmp-identical to the sat 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1. This is what makes x1's
     reading the release's. It holds because nothing in src/ or include/ depends on line numbers or file text (no __LINE__, __FILE__,
     __DATE__, __TIME__, __COUNTER__, no assert()); a comment-only rewrite was built and cmp-identical (evidence/
     d_a3_8_rev2_identity_checks.txt section 5). If the cmp fails, nothing freezes on x1's reading: back to review.
   - The release name. The only build-time string is AMINDS_IMAGE_NAME (src/hal/rpi4/CMakeLists.txt:366-476), a string literal in .rodata
     printed by the banner (src/hal/rpi4/main.c:3512). The release recipe names the F images r0563a3-f (build_r0563_a3_images.sh:85), x1
     was r0563v2a-f. Measured (evidence/d_a3_8_rev2_identity_checks.txt sections 2-4): with the release name the image is 9582470f...
     (the investigation's img-v2a), 6 bytes from 3eb38e99 (five of the name, one string address in kernel_main), every section at the
     same address and size, 1,353 of 1,353 functions identical normalised (R0564's image_compare.py), SC1 PASS. So the identity is proved
     with the research name, and the release-name image differs only in that string; the name cannot change the code's layout (it is
     data; .bss is 4,096-aligned and a name up to 756 bytes longer cannot move it). The shipped image (name r0563a3-f, power-on diskette
     Wb13_1.adf) relates to it as R0564's did at its freeze: image_compare.py finds only boot.S's hang different (the __bss_start literal,
     8 bytes lower), every .bss symbol, g_machine included, at the same address. Both comparisons are recorded at the freeze; any other
     difference returns to review.
   - If main's src/, include/ or src/hal/ changes before R0563 merges (R0563 rebased onto it), the identity with x1 no longer holds and
     rule L on Spooky Town must be re-read on the board on the rebased F image before the freeze (and item 4's base re-pinned by (h) if
     the shipped image changed). Today main has not changed them since b44ecff7 (evidence section 6).
   - tests/check_smp_barrier.sh's B12 pin of src/machine/am_chipset.c moves (from A3's 7474e9cc...; the value is the release text's, computed
     at Gate 3: not 74aa1697..., 7e87c2d9's, since the comments change), the previous value on its line; R0563's declared hunk
     tests/host/declared/src__machine__am_chipset.c.patch is re-cut (CS7).
   - check_ipl_text.sh per item 3, its header (:4-12) listing the fourth exception and no longer saying derive_ipl is untouched; mutant A3-7.
   - check_cck_structure.sh per item 4: the building mode, --selftest (2), the wiring; its header's "NOT WIRED" paragraph (:31-33) replaced.
   - The comment sweep: am_chipset.c (item 5); check_ipl_text.sh:4-6; c6_attrib.py:60-61 ("which A2 factored out of derive_ipl (the base's
     derive_ipl holds the same loop)": in the new machine derive_ipl holds the loop again, D-A3.8).
   - The annotations of item 2 (ADR :716, :812, :1100; spec_rev2.md and spec_rev2.txt :27 and :46).
   - C-6's record (gate3_record.md) annotated: the counts passed and the structure did not; check_cck_structure.sh is the criterion from
     D-A3.8 on.
   - The R0563 row of the state file; R-IPL-STAMPS's row amended per item 7.
   - Full verify on the Gate 3 commit (N-1): it was not run on 7e87c2d9, where B12 and CS7 are the failures expected. Any other failure
     returns the release to review.

7. Consequences.
   - Rule L's room on Spooky Town after D-A3.8 (x1 against the shipped image's first boot): at t = 10, 287 us of the 2,742 us room are used
     (2,455 us left); at t = 120, 1,528 us of the 2,140 us room are used, 612 us left. The same image booted twice differed by 246 us at
     t = 120 (-2,860 / -3,106; board_investigation.md:77-78), so the t = 120 residual is about six times the boot-to-boot spread, read on
     one boot. Its cause is NOT established: A3's step loop still differs from the shipped one (215 instructions in changed regions: D-A3.4's
     poll and A2's stamps) and is a candidate, but the investigation did not separate it (board_investigation.md section 8, "t = 120's
     cause separately from t = 10's"; "how much ... belongs to the tick and how much to the step loop"). The sitting notes' sentence that
     attributed it to the step loop is corrected (sitting_notes.md).
   - R-IPL-STAMPS is amended (no longer "unchanged"), appended to its row: "[D-A3.8] On the V2a reading (R0563 boot x1) Spooky Town's
     t = 120 is 1,528 us later than the shipped machine, 612 us inside rule L; not attributed (the stamps and D-A3.4's poll are candidates,
     the tick's other layout differences not excluded). Added trigger: any later F reading on Spooky Town at t = 120 below -4,388 us, or a
     release that touches the step loop, re-reads this residual."
   - The derivation is written twice: a maintainability cost (Manifest section 7.3, fourth) taken for performance (third), held by item 3.
   - Any later release that touches am_chipset.c, am_bus.c or am_machine.c can still fail t = 10 or t = 120 (board_investigation.md
     section 7 E): item 4 guards the one mechanism found, not every one.

8. Alternatives (Manifest section 7.5).
   (A) Accept A3's reading as sat (t = 10 -39,498 us, t = 120 -10,525 us) for Eon's correction, rule L failing (Q1 (b)). His rule L, as he
       restated it at R0558, would not hold on the shipped machine.
   (B) Hold R0563 until core 0 has room (R-CLEAN-CORE2, R0561) (Q1 (b)). No date; Eon's correction waits.
   (C) Keep A2's wrapper and steer the compiler: attributes on the wrapper or on ipl_level_of (noinline, always_inline), a per-file flag, or
       a pragma. Untested; as compiler-dependent as D-A3.8, and less transparent (the reason would live in a build flag, not in the text);
       it would need its own research boot. Not proposed.
   (D) Re-cut the Reference's patch to main's text, so that both trees carry no wrapper: rejected by D-A3.7 (the Reference keeps A2's text);
       it would correct the Frozen Reference a second time for a reason that is not behaviour.
   (E) V2b, V2a plus A3's fields moved after every existing field: rejected in board_investigation.md section 7 (it touches ADR-0041 A1 D5
       O5's "last bytes" rule) and not needed (V2a alone restores the structure).


C. The condition, as declared and as read: MET.
   Declared before the boot (run_sheet_v2a.md): ratification is proposed only if the research boot x1 (kernel8-r0563-x1-f-spooky-v2a.img,
   sha256 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1; log r0563_x1_f_spooky_v2a.log) reads rule L holding in EVERY
   window (lead_min_us >= -5,000 us, t = 10 and t = 120 included).
   Read (sitting_notes.md, "The research boot x1"): his words "avvio x1 completato"; banner r0563v2a-f, branch research-r0563-v2a f03f8b28
   (src/ and include/ = 7e87c2d9's); no FATAL or WARNING; throttled 0 in all 76 status lines; rule_l_reader.py: 76 windows, 0 fail; t = 10
   -2,545 us (late 47), t = 120 -4,388 us (late 71). Revision 1's questions for a refuting or inconclusive reading (its Q3, Q4) are moot.
   What the reading makes the release's, and what it does not: see item 6 (the mandatory cmp, the name, a rebase).


What the host shows (evidence/v2a_research_host_and_image.txt):
   - the machine is A3's: the complete AMBAR2 barrier stream (--barrier-groups) byte-identical to A3's C-7 digests on all five titles
     (Spooky Town 18,500, Eon 5,700, Workbench 1.3 6,000, Capricorn One 12,000, State of the Art 12,800), F/S/END lines equal; the
     investigation's work_count over 6,100 fields of Spooky Town byte-identical to A3's;
   - the Oracle at epsilon = 0, serial, on the five titles (oracle_r0563.sh);
   - R0563's host tests (check_ipl_text, T-DIFF, T-EQUIV, both trees' test_ipl_write_latency) PASS (full verify not run: item 6);
   - the delivered image: enter_one_cck.part.0 has the shipped image's structure (2,796 instructions, all 540 internal branch targets
     equal), the -g identity holds, T-ID identity PASS; the step loop still differs from the shipped one (215 instructions in changed
     regions: D-A3.4's poll and A2's stamps).
   The investigation's evidence is committed in evidence/investigation/ (its SHA256SUMS.txt; copied from /home/francesco/aminds-build/
   r0563-a3-invest/evidence/; counts, hashes, board-log figures and disassembly of the project's own code only).
