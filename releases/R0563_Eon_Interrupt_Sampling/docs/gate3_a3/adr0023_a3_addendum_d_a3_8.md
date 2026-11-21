ADR-0023 Amendment A3 - ADDENDUM D-A3.8, REVISION 3 (RATIFIED 2026-11-21)
=========================================================================

Status: RATIFIED by Francesco 2026-11-21. His answers, as received (AskUserQuestion, 2026-11-21):
  - D-A3.8: "a: ratifico (Recommended)";
  - the structural check, if the shape changes: "b: avviso + riga Spooky (Recommended)" (item 4: the check reports and does not block
    verify; a release whose image reads DIFFERS puts a Spooky Town rule-L row in its sitting plan);
  - the board Oracle rows of boots 5-7: "a: valgono (Recommended)" (item 9: they count for the release, recorded as an argument, not as a
    board measurement of the new code).
Written into docs/adr/0023-interrupt-backbone.md after A3's "Decisions of Francesco", as an addendum to A3 (its decision is numbered
D-A3.8 in A3.3's sequence; annotations elsewhere cite it as "D-A3.8 (A3.3)", so that it is not read as A3's section "A3.8: Scanline
determinism", N-5). Model in force for this revision and for Gate 3: Opus 5.5 (claude-opus-5-5).

Revision history:
  - Revision 1 (98dda7b5; as .md 66f0e552): blind Gate 2 attempt 1 BLOCKED (gate2_d_a3_8_blind_review_1.md: B-1, B-2, C-1..C-8,
    N-1..N-3); answered point by point in gate2_response_d_a3_8.md.
  - Revision 2 (3358b93c; as .md e710b012): blind Gate 2 attempt 2 PASS WITH CONDITIONS C-1..C-5, notes N-1..N-5
    (gate2_d_a3_8_blind_review_2.md, 30af89cd). Put to him with domande_a3_8.md (revision 2) and a revised question on item 4.
  - Revision 3 (this text, R0563 Gate 3 on D-A3.8): C-1 (item 2: every ratified text D-A3.8 changes, annotated), C-2 (item 6, the
    build-time strings restated), C-3 (item 6, the rebase clause widened to every build input, and the cmp on the commit that lands on
    main), C-4 (item 6, the runs outside verify in Gate 3's list), C-5 (item 4, rewritten on his answer b: report-only, the obligation, the
    base's rule, the cost); N-1 (item 8 (F)), N-2 (item 3), N-3 (the table), N-4 (item 2 (d)), N-5 (the citation form). Item 3's mutant
    becomes two: A3-7 (A3's wrapper restored, which no behaviour test can see) and A3-8 (revision 2's loop-bound mutant, renamed).

Why. The sitting of 2026-11-21 (sitting_notes.md, boot 1) read rule L failing on Spooky Town on A3's F image. The board investigation
(board_investigation.md) found the emulated workload unchanged (section 3: 2 steps in 3.6 M differ in the late stretch), core 0 about
1.5 % slower per field across the title at equal instructions (section 4), and one difference in the board image that correlates with
every late F image since R0559: the chipset tick enter_one_cck.part.0, which inlines derive_ipl, is laid out differently since A2 split
derive_ipl into ipl_level_of plus a one-line wrapper (section 6; the variants V2a and V0r show it both ways). The research image V2a (A3
with derive_ipl's pre-A2 text) was then sat as boot x1:

  image (Spooky Town, F)                 t = 10 lead_min_us (late)   t = 120 lead_min_us (late)   rule L (lead_min_us >= -5,000 us)
  R0564 shipped, two boots               -2,258 (46) / -2,261 (44)   -2,860 (69) / -3,106 (70)    holds
  A3 as sat (boot 1, r0563a3-f)          -39,498 (79)                -10,525 (78)                 FAILS at t = 10 and t = 120
  V2a research (boot x1, r0563v2a-f)     -2,545 (47)                 -4,388 (71)                  HOLDS, 0 of 76 windows fail

  throttled 0 in every status line of both R0563 boots. His words for boots 1 and x1, as received: "nessun rallentamento né crepitio".
  [Revision 3, N-3: the second R0564 boot's late count at t = 120, 70, was missing.]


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

2. The annotations. Each is added BELOW the ratified text it qualifies (after the table, for a table row); no ratified sentence is
   rewritten or deleted. The form: "> **[Annotated by D-A3.8 (A3.3), the addendum to ADR-0023 Amendment A3 (R0563), RATIFIED by
   Francesco 2026-11-21 ("a: ratifico (Recommended)"); 2026-11-21.]** *...*". Line numbers are those of 30af89cd (before any annotation).
   (a) The three A3 annotations that read "The trees differ exactly in D-A3.1 to D-A3.6": docs/adr/0023-interrupt-backbone.md:716 (on
       A2.5), :812 (on A2.10) and :1100 (A3.6 item 6). Each gains: "And in D-A3.8 (A3.3): in the new machine derive_ipl keeps main's
       pre-A2 text instead of A2's one-line wrapper over ipl_level_of, so the trees also differ there; check_ipl_text.sh (its item 7)
       holds the two texts of the derivation equal, statement for statement, and the Reference keeps the wrapper (D-A3.7)."
   (b) The check's definition, extended by item 3 [C-1]: ADR-0023 D-A3.7's "The cost of this choice" paragraph (:995, "check_ipl_text.sh
       changes from 'equal bodies' to 'equal bodies except the declared lines'") and spec_delta.md 3.4 (:104-124, what check_ipl_text.sh
       holds): the fourth declared exception, derive_ipl (item 3), and the mutants A3-7 and A3-8.
   (c) The acceptance criterion for the board compiler's output [C-1]. Item 4 makes the STRUCTURE the criterion that stands for the board
       reading (C-6's counts passed on A3 as sat, whose layout failed rule L), so these are annotated:
       - ADR-0023 A3.5 (:1075): "The static count is the acceptance criterion; the board's PMU and rule L are the reading";
       - ADR-0023 A3.10 item 6 (:1205): the instruction budget by DWARF attribution;
       - spec_delta.md 5.1's heading (:255, "(the acceptance criterion)");
       - spec_delta.md 5.1 item 2 (:259): "A release merged first ... then moves the base and not the criterion". The structural check's
         base is different: pinned in the script and moved only by item 4 (e); a merge alone does not move it. The annotation names
         that difference;
       - spec_delta.md 5.1 criterion 2 (:264): an equal instruction count is necessary, not sufficient;
       - gate3_record.md section 14 (C-6's verdict): the counts passed and the structure did not.
   (d) The specification of A2 (item 1): docs/gate1/spec_rev2.md:27 (after its table) and :46, and the same places in its identical twin
       spec_rev2.txt: "In the new machine derive_ipl does not call ipl_level_of ... held equal ... by check_ipl_text.sh (its item 7). The
       Frozen Reference keeps the split as written here." [N-4] Revision 1's spec (docs/gate1/spec.md and spec.txt, :25 and :43) also
       prescribes the split; ADR-0023:560 already redirects readers to spec_rev2, and these two places receive a one-line annotation
       saying so.

3. The text check (check_ipl_text.sh, (1)) is extended so that the exception is real (until D-A3.8 it did not compare derive_ipl at all, so
   V2a passed it unchanged). Bodies are read by body() (comment-stripped, whitespace collapsed; the compared text starts at the function's
   name, so it includes the signature), and the substitutions are applied in the manner of declared() (check_ipl_text.sh:53-71): each `old`
   is a WHOLE STATEMENT (or the signature) that must occur EXACTLY ONCE in the body it is applied to, else FAIL.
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
     Because the compared text includes the signature, intena occurs three times in it (the signature, the gate, the mask) and intreq
     twice; S1, S2 and S4 rewrite those statements whole, so no bare identifier is substituted [revision 3, N-2]. Everything else (the
     declarations, the loop and its bound, the table lookup) must be equal character for character, so the second text cannot drift from
     the first without failing verify.
   - The return types lie outside body()'s text: comment-blind, "static void derive_ipl(am_chipset_t *chipset)" occurs exactly once in
     the new machine's am_chipset.c.
   - The script's header lists it as the fourth declared exception, beside the three of D-A3.2 and D-A3.3 (the merge test, the clock read,
     the store); it is the script's item (7).
   Prototyped outside the release's script (evidence/d_a3_8_rev2_identity_checks.txt section 7): PASS on 7e87c2d9; FAIL on A3 as sat
   (baa3af27, the wrapper); FAIL on the loop-bound mutant.
   The mutants, the new machine only, added to mutate_ipl_write_latency.sh, which runs outside ctest (CMakeLists.txt:2571, "The mutants
   (mutate_ipl_write_latency.sh) ... are Gate 3 runs outside ctest"):
     A3-7  derive_ipl's body replaced by A3's one-line wrapper (the text the board read late; behaviour-equivalent, so only T-TEXT can
           kill it);
     A3-8  derive_ipl's loop bound 14u -> 13u (revision 2's mutant, then named A3-7).
   In each variant's scratch tree check_ipl_text.sh is run from its own path inside that tree (its ROOT is derived from its location); both
   mutants must be killed by T-TEXT; the behaviour tests' killers are printed as measured, not predicted. Every other variant runs T-TEXT
   too, and M0 must pass it. Recorded in docs/gate3_a3/evidence/mutants_final.txt.

4. The structural check enters verify, REPORT-ONLY (his answer "b: avviso + riga Spooky (Recommended)"; revision 3, C-5; this replaces
   revision 2's blocking wiring, its (h) included): releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh (the
   investigation's option D, committed f03f8b28) gains the mode --verify, which builds both ELFs, and is wired as R0559's
   check_audio_loop_split.sh is.
   (a) The base is PINNED in the script: BASE_COMMIT = 821139e15a58376e6f80f1e2c9b82de607e77de3 (main when x1's control was built; its
       src/ and include/ are R0564's freeze code, unchanged since b44ecff7), extracted by git archive outside every work tree and built
       with R0564's control recipe (name r0564-f, disk spooky_town_fixed.adf, the F configuration). Its kernel8.img must be BASE_IMG =
       357b3311471501661c41db39196e9075aea743d022f5c5d641c820b7c59b46f9, R0564's sat F Spooky image (whose rule-L reading is the
       reference), and its ELF BASE_ELF = fdeaf99e8e74ab8d1c3baf692f0b4cb6ddfd1e1f53c2ee50a1e4dcca3643b995 (R0564's freeze control).
       With the pinned compiler, a base that does not rebuild to those bytes is an input that is not the pinned one: exit 2 (FAIL). A
       base cache (CCK_BASE_CACHE) is used only when its two files have exactly those sha256: then they are the base by their bytes.
   (b) The candidate is the tree under test (verify's own source tree), built outside it with the release recipe's F image on Spooky Town
       (name r0563a3-f, disk spooky_town_fixed.adf); base and candidate configure logs must contain "R0546 flip: ON, cut: ON, cal: OFF",
       "R0542 cores: ON" and "R0564 disk menu: ON", else exit 2.
   (c) The compiler: the first line of aarch64-none-elf-gcc --version is compared with BASE_GCC = "aarch64-none-elf-gcc (Arm GNU Toolchain
       15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203". Another compiler is a change of exactly the kind the check exists for: the result
       is DIFFERS (report-only) whatever the comparison prints, since neither image is then the one the reading stands for.
   (d) What fails (exit 2, FAIL, never skipped, as check_audio_loop_split.sh:44-45): no Kickstart ROM (AMINDS_KICKSTART_ROM, read in
       place), no board toolchain, a base commit that cannot be extracted, a configure or build failure, a configure log without the F
       configuration's lines, a base not rebuilt to the pinned bytes by the pinned compiler, an objdump failure. A check that cannot read
       must not read as PASS.
   (e) What is reported and does not fail verify: SC1 (enter_one_cck.part.0 the base's structure: the masked instruction sequence and
       every internal branch target equal) and SC2 (the hot functions A3 does not change), as before; SC3 printed for information; SC0
       does not apply (no delivered image). The verdict line is "check_cck_structure: PASS (...)" or "check_cck_structure: DIFFERS (REPORT
       ONLY, ...)", and the exit is 0 in both. A non-matching function prints "[DIFFERS]", not "[FAIL]".
   (f) THE OBLIGATION (the rule his answer b sets). A release whose F image reads DIFFERS on this check (SC1 or SC2, or another compiler)
       must put a Spooky Town rule-L row in its sitting plan: its own F image on spooky_town_fixed.adf, rule L read by rule_l_reader.py
       on his capture (lead_min_us >= -5,000 us in every window, t = 10 and t = 120 included), the log named. Its run sheet must say so,
       citing the check's verdict line and the functions that differ. The same rule is written in R-IPL-STAMPS's row of the register,
       which owns the residual this check guards (item 7). A release that reads PASS has no obligation from this check; every other rule
       of its sitting plan stands (rule L on Spooky Town is a row whenever his standing rules ask for it).
   (g) THE BASE MOVES by commit, with the release that freezes (the obligation, not the base, is what carries a board reading). Precisely:
       BASE_COMMIT, BASE_IMG, BASE_ELF and, if it changed, BASE_GCC change together, in one commit, only in a release's freeze commit (or
       the record commit of the same freeze), to that release's own F Spooky Town image built by its F recipe from the freeze commit
       (the sha256 of its kernel8.img and ELF as built). It may move (i) when the check read PASS for that release, or (ii) when the check
       read DIFFERS and that release's sitting carried the Spooky Town rule-L row on that code and rule L held. It never moves in any other
       commit, and never to turn a DIFFERS into a PASS for a release whose sitting carried no such row. Moving is not required: an
       unmoved base keeps the comparison against R0564's sat image.
   (h) --selftest: the synthetic cases as before, plus (2) the mutant, as R0559's --selftest (2) restores the old guard
       (check_audio_loop_split.sh:38-42): in a scratch copy of the tree, derive_ipl's body replaced by A3's wrapper
       ("chipset->ipl = ipl_level_of(chipset->intreq, chipset->intena);"; the edited text must occur exactly once, exit 3 otherwise: a
       vacuous mutant), the F configuration; --verify on it must read DIFFERS at SC1 and exit 0. (Shown by hand before Gate 3: A3 as sat
       differs at SC1 with 456 instructions in changed regions, evidence/v2a_research_host_and_image.txt section 4.)
   (i) Wiring: ctest tests r0563_cck_structure (--verify) and r0563_cck_structure_selftest beside R0559's (CMakeLists.txt:4084-4085), and
       both commands, with an echo line, in verify's custom command beside R0559's (:4958-4959); both with CCK_BASE_CACHE in the build
       tree, so that a build tree builds the base once.
   (j) Its reach and its cost, stated plainly [C-5]. From D-A3.8 on, any release that reshapes enter_one_cck.part.0 or an SC2 function
       (most chipset or bus releases: R0561 when rebased, for example) and any compiler change reads DIFFERS, and so carries a Spooky
       Town board row that Francesco sits; verify stays green. Every verify run on a fresh build tree builds three more board images (the
       base, once per build tree; the candidate; the selftest's mutant). R0559's check, the precedent, has no pinned base and no such
       reach.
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
   The source says the same at derive_ipl (Gate 3; comment text only, the date and his words filled in):
     /*
      * ADR-0023 A3, addendum D-A3.8 (RATIFIED by Francesco 2026-11-21, "a: ratifico (Recommended)"): derive_ipl keeps main's (pre-A2)
      * text, statement for statement, instead of A2's one-line wrapper over ipl_level_of: the same function of the same two fields,
      * written twice ON PURPOSE. The reason is not behaviour. The board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined
      * per-colour-clock function (enter_one_cck.part.0) differently when derive_ipl is the wrapper, and on Spooky Town that layout broke
      * rule L (t = 10: -39,498 us with the wrapper, -2,545 us with this text; R0563 docs/gate3_a3/). WHY that layout costs time on the
      * Cortex-A72 is NOT established; the reading is one board boot. check_ipl_text.sh holds this text equal to ipl_level_of's;
      * check_cck_structure.sh says when the layout stops holding. The Frozen Reference keeps the wrapper (D-A3.7).
      */
   and above ipl_level_of (replacing the A2 sentence at :222-224 of 7e87c2d9, "the body is ipl_level_of ... derive_ipl stores its result
   exactly as before", which is no longer true of the new machine):
     * R0563 (ADR-0023 Amendment A2): the derivation as a function of two values, so that am_chipset_ipl_at applies THE SAME derivation to
     * the values a sample sees. In the Frozen Reference derive_ipl is a one-line wrapper over it; in the new machine derive_ipl carries
     * the same text written out (addendum D-A3.8), held equal by check_ipl_text.sh.

6. Gate 3 work:
   - src/ and include/: 7e87c2d9's code, its statements taken literally (cherry-picked). Only the two comments of item 5 change
     (am_chipset.c:222-224 and :247-258 of 7e87c2d9). Taking the research text literally, instead of rewriting it at Gate 3, is what keeps
     the image the one sat at x1; a rewritten statement is a new image and needs its own boot. Checked: src/ differs from 7e87c2d9 only in
     comments (git diff 7e87c2d9 -- src include, every changed file's comment strip (gcc -fpreprocessed -dD -E -P) equal to 7e87c2d9's).
   - THE IDENTITY CHECK, MANDATORY at the Gate 3 commit and again at the freeze commit: from a clean clone, the research recipe's
     configuration and name (build_r0563_v2a_image.sh's: the F configuration, name r0563v2a-f, disk spooky_town_fixed.adf) must give a
     kernel8.img cmp-identical to the sat 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1. This is what makes x1's
     reading the release's. It holds because nothing in src/ or include/ depends on line numbers or file text (no __LINE__, __FILE__,
     __DATE__, __TIME__, __COUNTER__, no assert()); a comment-only rewrite was built and cmp-identical (evidence/
     d_a3_8_rev2_identity_checks.txt section 5). If the cmp fails, nothing freezes on x1's reading: back to review.
   - The build-time strings [revision 3, C-2; revision 2 said "The only build-time string is AMINDS_IMAGE_NAME", which is false: the
     range it cited, src/hal/rpi4/CMakeLists.txt:366-476, also compiles in the power-on diskette's name AMINDS_DISK_IMAGE (:461-474) and
     the configuration string _img_cfg (:469)]. The claim that holds, and is measured, is this: between x1's recipe and the release
     recipe's F image the ONLY string that differs is AMINDS_IMAGE_NAME (the diskette, spooky_town_fixed.adf, and the configuration are
     the same), a string literal in .rodata printed by the banner (src/hal/rpi4/main.c:3512). The release recipe names the F images
     r0563a3-f (build_r0563_a3_images.sh:85), x1 was r0563v2a-f. Measured (evidence/d_a3_8_rev2_identity_checks.txt sections 2-4): with
     the release name the image is 9582470f... (the investigation's img-v2a), 6 bytes from 3eb38e99 (five of the name, one string address
     in kernel_main), every section at the same address and size, 1,353 of 1,353 functions identical normalised (R0564's
     image_compare.py), SC1 PASS. So the identity is proved with the research name, and the release-name image differs only in that
     string; the name cannot change the code's layout (it is data; .bss is 4,096-aligned and a name up to 756 bytes longer cannot move
     it). The shipped image (name r0563a3-f, power-on diskette Wb13_1.adf: the diskette string differs as well, as at every freeze since
     R0555) relates to it as R0564's did at its freeze: image_compare.py finds only boot.S's hang different (the __bss_start literal, 8
     bytes lower), every .bss symbol, g_machine included, at the same address. Both comparisons are recorded at Gate 3 and again at the
     freeze; any other difference returns to review.
   - The rebase clause [revision 3, C-3; revision 2 named only src/, include/ and src/hal/]. The board image depends on every build input:
     src/ (src/hal/ included), include/, tools/rpi4-baremetal.toolchain.cmake, third_party/fatfs, and the CMakeLists that configure the
     board build (src/hal/rpi4/CMakeLists.txt; the root CMakeLists.txt for the host). If main changes any of them before R0563 merges
     (R0563 rebased onto it), the identity with x1 no longer holds by construction, and rule L on Spooky Town must be re-read on the board
     on the rebased F image before the freeze. And in every case the mandatory cmp is made ON THE COMMIT THAT ACTUALLY LANDS ON main (the
     merge or freeze commit), not only on the Gate 3 commit: that covers every input, named or not. Today main has not changed them since
     b44ecff7 (git diff b44ecff7 origin/main -- src include tools third_party CMakeLists.txt: empty; Gate 3 record).
   - The runs outside verify [revision 3, C-4]: CMakeLists.txt:2571 says the Oracle and the Eon check run outside ctest, so verify does
     not cover them. At the Gate 3 commit, recorded: the Oracle at epsilon = 0, serial, on the five titles (oracle_r0563.sh); the cores
     Oracle on four titles (releases/R0555_Spooky_Real_Time/tests/host/oracle_r0555.sh: State of the Art, Capricorn One, Workbench 1.3,
     Spooky Town); the Eon check (eon_script_check.sh: the wolf part at field 4913, late 0); the C-7 barrier streams equal to A3's
     digests on the five titles; the mutants. None is argued as carried over from 7e87c2d9: each is run on the Gate 3 build.
   - tests/check_smp_barrier.sh's B12 pin of src/machine/am_chipset.c moves (from A3's 7474e9cc...; the value is the release text's,
     computed at Gate 3: not 74aa1697..., 7e87c2d9's, since the comments change), the previous value on its line; R0563's declared hunk
     tests/host/declared/src__machine__am_chipset.c.patch is re-cut (CS7).
   - check_ipl_text.sh per item 3, its header listing the fourth exception and no longer saying derive_ipl is untouched; mutants A3-7, A3-8.
   - check_cck_structure.sh per item 4: the building mode, --selftest (2), the wiring; its header's "NOT WIRED" paragraph annotated.
   - The comment sweep: am_chipset.c (item 5); check_ipl_text.sh's header; c6_attrib.py:60-61 ("which A2 factored out of derive_ipl (the
     base's derive_ipl holds the same loop)": in the new machine derive_ipl holds the loop again, D-A3.8).
   - The annotations of item 2.
   - The R0563 row of the state file; R-IPL-STAMPS's row amended per item 7 and item 4 (f).
   - Full verify on a clean clone of the Gate 3 commit. Any failure beyond the expected moved pins returns the release to review.

7. Consequences.
   - Rule L's room on Spooky Town after D-A3.8 (x1 against the shipped image's first boot): at t = 10, 287 us of the 2,742 us room are used
     (2,455 us left); at t = 120, 1,528 us of the 2,140 us room are used, 612 us left. The same image booted twice differed by 246 us at
     t = 120 (-2,860 / -3,106; board_investigation.md:77-78), so the t = 120 residual is about six times that spread, read on one boot;
     that pair is not a clean repeat (its second boot, R0564's boot 4, had the menu open: releases/R0564_Disk_Menu/docs/gate5_freeze.md:35),
     so the spread itself is uncertain [N-1]. Its cause is NOT established: A3's step loop still differs from the shipped one (215
     instructions in changed regions: D-A3.4's poll and A2's stamps) and is a candidate, but the investigation did not separate it
     (board_investigation.md section 8, "t = 120's cause separately from t = 10's"; "how much ... belongs to the tick and how much to the
     step loop"). The sitting notes' sentence that attributed it to the step loop is corrected (sitting_notes.md).
   - R-IPL-STAMPS is amended (no longer "unchanged"), appended to its row: "[D-A3.8 (A3.3)] On the V2a reading (R0563 boot x1) Spooky
     Town's t = 120 is 1,528 us later than the shipped machine, 612 us inside rule L; not attributed (the stamps and D-A3.4's poll are
     candidates, the tick's other layout differences not excluded). Added trigger: any later F reading on Spooky Town at t = 120 below
     -4,388 us, or a release that touches the step loop, re-reads this residual. And the run-sheet rule of D-A3.8 item 4 (f): a release
     whose F image reads DIFFERS on check_cck_structure.sh puts a Spooky Town rule-L row in its sitting plan, and its run sheet says so."
   - The derivation is written twice: a maintainability cost (Manifest section 7.3, fourth) taken for performance (third), held by item 3.
   - Any later release that touches am_chipset.c, am_bus.c or am_machine.c can still fail t = 10 or t = 120 (board_investigation.md
     section 7 E): item 4 guards the one mechanism found, not every one; and by his answer b it guards by an obligation, not by a block.

8. Alternatives (Manifest section 7.5).
   (A) Accept A3's reading as sat (t = 10 -39,498 us, t = 120 -10,525 us) for Eon's correction, rule L failing. His rule L, as he
       restated it at R0558, would not hold on the shipped machine.
   (B) Hold R0563 until core 0 has room (R-CLEAN-CORE2, R0561). No date; Eon's correction waits.
   (C) Keep A2's wrapper and steer the compiler: attributes on the wrapper or on ipl_level_of (noinline, always_inline), a per-file flag, or
       a pragma. Untested; as compiler-dependent as D-A3.8, and less transparent (the reason would live in a build flag, not in the text);
       it would need its own research boot. Not proposed.
   (D) Re-cut the Reference's patch to main's text, so that both trees carry no wrapper: rejected by D-A3.7 (the Reference keeps A2's text);
       it would correct the Frozen Reference a second time for a reason that is not behaviour.
   (E) V2b, V2a plus A3's fields moved after every existing field: rejected in board_investigation.md section 7 (it touches ADR-0041 A1 D5
       O5's "last bytes" rule) and not needed (V2a alone restores the structure).
   (F) More evidence before ratifying [revision 3, N-1]: the investigation's options B (a control boot of V0r, main plus the split alone)
       and C (L1I counters), board_investigation.md:218-226, and a repeat boot of 3eb38e99 (the t = 120 margin, 612 us, rests on one boot,
       and the only spread measure comes from a pair that is not a clean repeat). Each costs a board boot and would narrow the NOT
       ESTABLISHED items of item 5; none is needed for rule L as read. Not chosen: he ratified on the reading as it stands.
   (G) The structural check blocking verify (revision 2's item 4, his option a on item 4): every release that reshapes the tick would fail
       verify until a board reading moved the base. Not chosen: his answer b.

9. The board Oracle rows of boots 5-7 (his answer "a: valgono (Recommended)"). The board Oracle rows of the A3 sitting (boots 5, 6 and 7:
   State of the Art, Capricorn One, Workbench 1.3, all PASS; sitting_notes.md) were made with A3's code (baa3af27), whose derive_ipl is
   A2's wrapper. They count for the release. This is an ARGUMENT, recorded as one, not a board measurement of the new code: on the host
   the new machine's output equals A3's on all five titles (the same barrier stream, the Oracle at epsilon = 0; Gate 3 record), the
   change is a C text with the same meaning that changes only how the compiler lays the code out, the derive_ipl text that returns is
   main's, which passed on the board in every release up to R0564, and the board Oracle compares the board's output with the host's,
   which has not changed. No new H row is required by D-A3.8.


C. The condition, as declared and as read: MET.
   Declared before the boot (run_sheet_v2a.md): ratification is proposed only if the research boot x1 (kernel8-r0563-x1-f-spooky-v2a.img,
   sha256 3eb38e99475e4151c5eb7b6b574405db2f1ad7f96f47abdaa31c2496e6030ad1; log r0563_x1_f_spooky_v2a.log) reads rule L holding in EVERY
   window (lead_min_us >= -5,000 us, t = 10 and t = 120 included).
   Read (sitting_notes.md, "The research boot x1"): his words "avvio x1 completato"; banner r0563v2a-f, branch research-r0563-v2a f03f8b28
   (src/ and include/ = 7e87c2d9's); no FATAL or WARNING; throttled 0 in all 76 status lines; rule_l_reader.py: 76 windows, 0 fail; t = 10
   -2,545 us (late 47), t = 120 -4,388 us (late 71). Revision 1's questions for a refuting or inconclusive reading (its Q3, Q4) are moot.
   What the reading makes the release's, and what it does not: see item 6 (the mandatory cmp, the name, a rebase).


What the host shows (evidence/v2a_research_host_and_image.txt; repeated on the Gate 3 build, gate3_d_a3_8_record.txt):
   - the machine is A3's: the complete AMBAR2 barrier stream (--barrier-groups) byte-identical to A3's C-7 digests on all five titles
     (Spooky Town 18,500, Eon 5,700, Workbench 1.3 6,000, Capricorn One 12,000, State of the Art 12,800), F/S/END lines equal; the
     investigation's work_count over 6,100 fields of Spooky Town byte-identical to A3's;
   - the Oracle at epsilon = 0, serial, on the five titles (oracle_r0563.sh);
   - R0563's host tests (check_ipl_text, T-DIFF, T-EQUIV, both trees' test_ipl_write_latency) PASS;
   - the delivered image: enter_one_cck.part.0 has the shipped image's structure (2,796 instructions, all 540 internal branch targets
     equal), the -g identity holds, T-ID identity PASS; the step loop still differs from the shipped one (215 instructions in changed
     regions: D-A3.4's poll and A2's stamps).
   The investigation's evidence is committed in evidence/investigation/ (its SHA256SUMS.txt; copied from /home/francesco/aminds-build/
   r0563-a3-invest/evidence/; counts, hashes, board-log figures and disassembly of the project's own code only).
