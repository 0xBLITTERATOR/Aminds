R0565 - GATE 4 REWORK RECORD (2026-11-22): ADR-0026 A3 addendum D-A3.1 (A3.2), D's clause in the equivalent text t7c
==================================================================================================================

- Model in force: Opus 5.5 (claude-opus-5-5), run as the gate-new-mechanism-implementation subagent on the coordinator's brief. The
  repository's .claude/settings.json carries no model key. No fallback observed.
- Bounds: his words, as received (2026-11-22), to the session's question ("R0565, Spooky Town t=10: ratifichi un'aggiunta in stile
  D-A3.8? ..."): "a: ratifico (Recommended)". The addendum's text is docs/gate4/adr0026_a3_addendum.md, revision 1, appended verbatim to
  docs/adr/0026-bitplane-dma.md. Its blind Gate 2 has NOT been run (his question names it as the next step).
- Branch r0565-gate3, worktree /home/francesco/aminds-build/r0565-gate3-wt, from 83276559 (then 294e90d0 and 41fbbe16, the coordinator's
  sitting notes, pulled before committing). TMPDIR=/home/francesco/aminds-build/tmp, nice -n 19, at most two heavy jobs, verify alone. The
  ROM and the ADFs were read in place; no ROM, ADF or frame byte is committed.
- NOTHING WAS DONE ON THE BOARD. Bare-Metal Target Validation is Francesco's alone. Nothing was placed in /home/francesco/aminds-target-images/.
- No rule A-G changed. reference/ and golden/ untouched (git diff 294e90d0 HEAD -- golden reference: empty). No tag created or moved.
- Paths are under releases/R0565_Games_Corrections/ unless they start with / or name a top-level directory; evidence/ is
  docs/gate4/evidence_t7c/.


1. COMMITS
----------
  db70243a  THE CODE COMMIT. src/machine/am_chipset.c (the clause and its reason comment; the only src/ or include/ change); check_r0565_twins.sh
            (D's one declared substitution); check_d_addendum_equiv.sh (new) and its ctest/verify wiring in CMakeLists.txt; mutate_games.py
            (D-M1..D-M3 per tree); B12's pin; CS7's re-cut R0565 am_chipset.c hunk; build_r0565_images.sh's optional t7c argument.
  c0980f98  documents: the addendum (revision 1) appended to ADR-0026, its annotations (A3's status, A3.5, spec D, spec J item 7), the run
            sheet.
  d4010980  this record, the evidence, item 9 of the addendum and the run sheet brought up to date with c2's board Oracle PASS (41fbbe16).
  (rework)  the blind Gate 2 attempt 1 rework (section 13): the addendum's revision 2 (both copies), t10_investigation.md, run_sheet_2.md,
            this record, the investigation's evidence (evidence/investigation/), the register row R-CCK-TEXT-STEER, the response.
  The proofs below are of db70243a; the later commits change documents only (no build input).


2. THE SOURCE
-------------
- bpl_ddf_window's extra-unit test, in the new machine only:
    was  if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {
    now  if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {
  with an 18-line reason comment above it (the addendum's item 5). The statement is the investigation's edit-t7c.py, literally.
- The comment strip (gcc -fpreprocessed -dD -E -P) of the release's am_chipset.c equals the research tree's
  (/home/francesco/aminds-build/r0565-t10-invest/src-t7c-chk/src/machine/am_chipset.c), sha256 48b906f7...; every other file of src/,
  include/, tools/, third_party/ and CMakeLists.txt equal to the research tree (diff -r).
- The Reference keeps the spec's text (reference/src/machine/am_chipset.c:4278, unchanged).
- Facts in the project's conventions: no CPU state; no MASK/MATCH (no opcode decoded); no CCR; no fallible operation; no A7 aliasing; no PC
  advancement: the change is a C text of a chipset predicate with the same value for every input.


3. THE EQUIVALENCE (check_d_addendum_equiv.sh; evidence/equivalence_run.txt)
------------------------------------------------------------------------------
  [PASS] the texts: the new machine's bpl_ddf_window holds the addendum's clause once, the Reference's the spec's clause once
  [PASS] bpl_window_t equal in both trees; AM_CHIPSET_DDF_MIN 0x0018u, AM_CHIPSET_DDF_MAX 0x00D8u in both; the function reads ddfstrt and
         ddfstop only
  cases 2097152; the new machine against the Reference: 0 differ; the control (D removed) against the Reference: 140800 differ
  check_d_addendum_equiv: PASS
- It reads both trees' live texts (not copies, which is how the investigation's ddf_equiv.c did it). ctest games_d_addendum_equiv PASS.
- TEST-AUTHORING BUG, found and fixed before the commit: the first version read AM_CHIPSET_DDF_MIN/MAX from include/aminds/am_chipset.h,
  but they are defined in src/machine/am_chipset.c (:4124-4125); it stopped with a Python traceback ("the texts could not be read") and
  never read as PASS. It now reads them from the two am_chipset.c files.
- Negative runs (a scratch copy of src/machine, include/aminds and reference/'s, deleted after): the spec's text back in the machine ->
  FAIL (the addendum's clause found 0 times); the rounding mask 0xFFF8u -> 0xFFF0u in the machine -> FAIL, 494,592 cases differ.


4. THE TWINS (check_r0565_twins.sh) AND THE MUTANTS
----------------------------------------------------
- check_r0565_twins: PASS. "D bpl_ddf_window: equal in both trees but for the one declared substitution of D-A3.1 (A3.2) (86 / 68 lines),
  signature present"; every other row unchanged.
- Negative runs (same scratch copy): N1 the spec's text back in the machine -> FAIL ("the addendum's text 0 time(s) in the new machine");
  N2 one other character of the machine's function -> FAIL ("DIFFER beyond the declared substitution"); N3 one word of the comment -> FAIL;
  N4 a wrong clause in the addendum's shape (clamped_stop >= $D4) -> FAIL (the signature line is missing; check_d_addendum_equiv also FAILS).
- The mutants (mutate_games.py on a clean clone of db70243a; evidence/mutants.txt): M0 PASS in both trees; R0565 MUTANTS: PASS (26 of 26
  killed), the same killers as Gate 3's run 2. D-M1: T-D T-D-SWEEP; D-M2: T-D T-D-LINE T-D-SWEEP; D-M3: T-D T-D-SWEEP, each in both trees.
  C-M2 is killed by a crash (SIGSEGV), as at Gate 3.
- The re-anchored pairs are the same mutation (evidence/mutant_pairs_equiv.txt; a scratch program from both trees' texts with each
  mutant's own per-tree edit, its generator kept as evidence/mutant_pairs_equiv.py.txt): over all 2,097,152 inputs, D-M1 new against D-M1
  ref 0 differ, D-M2 0, D-M3 0; each mutant against the unmutated rule 7,680, 140,800 and 7,680 (7,680 = A3.0's 480 x 16).


5. THE PINS
-----------
- B12 (tests/check_smp_barrier.sh): src/machine/am_chipset.c b32242072afef039... -> 53277fbf8ca481b988e6a4e380f7d8fd6924e8d16b5a40313888e0de92c052cd,
  the previous value on its line; a dated note in the table's comment. smp_barrier_check PASS (19 rules, 0 failed).
- CS7 (R0541's off_preprocessed_identity.sh): R0565's tests/host/declared/src__machine__am_chipset.c.patch re-cut by R0563's method: the
  layered base (09558f1d plus every declared hunk up to R0563's, the script itself run to just before its R0565 loop), the old hunk
  applied, git diff --no-index, path prefixes normalised. The method first reproduced the OLD hunk byte for byte (cmp); then the same
  substitution as in src/ was applied to the layered tree and the hunk cut again: sha256 1c76366d... -> c2d325e6c4191ffe..., the hunk
  header @@ -4260,7 +4294,12 @@ -> @@ -4260,7 +4294,30 @@ and the two later hunks' new-side line numbers shifted by 18. CS7 PASS.
- No barrier pin, no golden, no Reference pin moves (sections 6 and 7).


6. THE HOST RUNS (clean clone of db70243a, CMAKE_BUILD_TYPE=Release, /home/francesco/aminds-build/r0565-t7c-host; refexport --version
   id=db70243a180ca10082331e26e7a875072023727b, clean)
-----------------------------------------------------------------------------------------------------------------------------------
- THE SERIAL ORACLE (oracle_r0565.sh; evidence/oracle_serial.txt): R0565 ORACLE: PASS, ORACLE_EXIT=0. State of the Art 12,800, Capricorn
  One 12,000, Workbench 1.3 6,000: (G) the corrected Reference's F lines equal golden/ line by line and END equal; (O) frames and audio
  VERDICT PASS (rows differing 0, samples differing 0) and the machine's F lines equal the Reference's. Spooky Town 18,500 (20,537,807
  samples) and Eon 5,700: (O) the same. 21 PASS, 0 FAIL, as at Gate 3.
- THE BARRIER STREAM (evidence/barrier_streams.txt): the complete AMBAR2 stream (refexport_new --barriers FIFO --barrier-groups, serial,
  R0563 C-7's method, oracle_r0565.sh's stages and field counts) into sha256sum, the t7c build against a build of the Gate 3 code (a clean
  clone of 294e90d0, whose src/ and include/ are df21fe79's; refexport_new id=294e90d0):
    spooky            d111fd1f92d245dd63c02c59114cd443cf863ecc13ae1b152382d0a460f71709  END total c60bf732935af992   EQUAL
    eon               d45a1f37a62cf1fc2e29f552755ca7aa1c6c8998980a6b707cbb0c23647ac216  END total 16292de04da1065f   EQUAL
    workbench_13      4418c6fbe981e6541a1d516c3147645b1efc45790c53660d5a25184633269cc1  END total 9df3d9665b2b2e92   EQUAL
    capricorn_one     926ee315d585ca78755d311b9e67973e6df890465f0a57eaef7cdb05443fa286  END total 77d72ec8c0a8a87f   EQUAL
    state_of_the_art  35605aead3d3aa1e1def0bd8a7de14c25e9a36f8c44e6a4ec749c89adee2637c  END total 09a5e6c63064033b   EQUAL
  and the five manifests (F, S, END lines) cmp-identical. (The Gate 3 record has no stream digests of its own; this baseline is the Gate 3
  code built now.)
- THE GOLDENS: golden/ untouched; the serial Oracle's (G) rows hold every F line and END of the three acceptance titles against it (END
  9df3d966..., 77d72ec8..., 09a5e6c6..., the Gate 3 record's values).
- THE CORES ORACLE (R0555's oracle_r0555.sh, one title at a time, each work directory deleted after; evidence/oracle_cores_<title>.txt):
  "ORACLE R0555: epsilon = 0 (<title>), every check holds, and an rcm FINDING - reported" on all four titles: Workbench 1.3 31 PASS,
  Capricorn One, State of the Art and Spooky Town 26 PASS each, 0 FAIL (the Gate 3 counts). Each exits 5 for the host-only rcm FINDING
  (the worker's largest per-replay CPU time, 0.45 to 3.17 ms here against the reading rule's 100 us), the reading Gate 3 and R0563 give: a
  host-scheduling quantity, the runs made while the mutants shared the host. Frames and audio exact against the Frozen Reference; the
  serial runs byte-equal prefixes of the cores runs.
- ctest (in the t7c host build, -j1, the R0565 and pin tests): 19 of 19 PASS - games_a..g in both trees, games_twins, games_d_addendum_equiv,
  games_refguard, smp_barrier_check, cores_off_preprocessed_identity.


7. THE IMAGES (built only; build_r0565_images.sh db70243a /home/francesco/aminds-build/r0565-images-t7c t7c, a clean clone outside every
   work tree; aarch64-none-elf-gcc (Arm GNU Toolchain 15.2.Rel1 (Build arm-15.86)) 15.2.1 20251203; T-ID against R0559's shipped base,
   a0c8f9dc... / ELF 88d0a1b2..., as at Gate 3; evidence/images.txt): "R0565 IMAGES: ALL CHECKS PASS"
-----------------------------------------------------------------------------------------------------------------------------------
  folder / kernel                                          | arm | name    | disk                  | bytes   | sha256 (img)
  ---------------------------------------------------------+-----+---------+-----------------------+---------+------------------------------------------------------------------
  kernel8-r0565-c3-f-spooky/kernel8-r0565-c3-f-spooky.img  | F   | r0565-f | spooky_town_fixed.adf | 955,620 | 8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a
  kernel8-r0565-c4-h-wb13/kernel8-r0565-c4-h-wb13.img      | H   | r0565-h | Wb13_1.adf            | 962,240 | 499216d0f94608e0e137588741e9c95a27415e232dd653568e0f3471d96d0184
  kernel8-r0565-shipped/kernel8-r0565-shipped.img          | F   | r0565-f | Wb13_1.adf            | 955,612 | 84efe43b040ef9fc4627933c229d4105a8854e501bd39f94c3ee4a0d2c97596d
  ELFs: c3 cf3d89b70b4c24510d204f13e3acee60e4efe0398d7400b51e1297dddf90dfcc; c4 baf2f8d073b1303b64dc734e935e9a888672d545c557474eddad00f92dab64d4;
        shipped 7e767ea2299135066057992d26862445317eb0bbbb1027ed4bdfa863162cd8a5.
  config.txt: c3 312cde05..., c4 4f05a835..., shipped 3a4a5ddf... (the Gate 3 shipped folder's, unchanged); each folder's SHA256SUMS and the
  top-level SHA256SUMS pass sha256sum -c.
- Each: the configure lines (F: "R0546 flip: ON, cut: ON, cal: OFF", "R0542 cores: ON", "R0564 disk menu: ON"; H: "R0546 flip: OFF",
  "R0564 disk menu: ON", board-hash=on id=db70243a180c), the name and disk tokens, tools/check_rpi4_boot_image.sh 41 PASS (.bss F 10,248,216
  / shipped 10,248,224 / H 10,766,848 bytes, as at Gate 3; g_machine 5,060,736), T-ID identity PASS on both F images.
- THE IDENTITY (the addendum's item 7): the c3 F Spooky image is cmp-identical to the investigation's research image
  /home/francesco/aminds-build/r0565-t10-invest/img-t7c-plain/kernel8.img (8d83b210...), and its ELF to the research ELF (cf3d89b7...). The
  recipe matches: the same F configuration, name r0565-f and disk spooky_town_fixed.adf as bimg.sh's, and the source differs only in the
  comment. So the image the sitting boots is the research image, by its bytes.
- The c4 H image embeds id=db70243a; its board_compare reads build-r0565-cmp in /home/francesco/aminds-build/r0565-images-t7c.build/
  (refexport_new at the same id, kept). Its config.txt's first line, written before c2's Oracle PASS, says "solo se l'Oracolo di c2
  fallisce"; the run sheet states the row's condition as it now stands.
- The shipped image is rebuilt (84efe43b...); it differs from Gate 3's (62080c2b...) by the clause, as the c3 image differs from c1.


8. THE LAYOUT AGAINST THE R0563 SAT x1 IMAGE (evidence/cck_strict_*.txt, evidence/layout_vs_x1.txt)
-------------------------------------------------------------------------------------------------
check_cck_structure.sh in its strict form (exit 1 on a difference), x1's ELF (2ccb5582..., /home/francesco/aminds-build/r0563-shipped/
build-research-spooky/, the image 3eb38e99... sat at R0563 boot x1) as the base:
  candidate                     | SC0  | SC1 enter_one_cck.part.0                         | SC2 (ten functions)
  ------------------------------+------+--------------------------------------------------+-----------------------------------------------
  c3 (t7c, 8d83b210...)         | PASS | DIFFERS: 2,796 -> 2,800 instr., 553 in changed   | 4 SAME (am_bus_present, am_bus_deliver_rows,
                                |      |   regions                                        |   cores_spin, bus_den_hand_over); 6 DIFFER
  c1 (sat, eb4cfcf4..., boot 1) | -    | DIFFERS: 2,796 -> 2,768 instr., 1,827 in changed | the same 4 SAME, the same 6 DIFFER with the
                                |      |   regions                                        |   same figures as c3
  The six SC2 differences are the same in c1 and c3 (enter_one_cck.lto_priv.0 52, enter_one_cck.constprop.0 64, am_bus_settle 63,
  am_bus_instruction_boundary 60, am_memory_read16 35, am_memory_write16 90 instructions in changed regions): C and G, not D. SC3 for
  information: guest_run_kickstart 1920 -> 1988 (452), am_bus_cpu_cycle 208 -> 220 (81), ks_field 1728 -> 1796 (1064 in c3, 1065 in c1).
  Against the check's pinned base (R0564's sat F Spooky ELF fdeaf99e...) c3 reads the same SC1 and SC2 figures (x1's tick is R0564's).
- The block order (DWARF attribution of the investigation's -g builds; imgg-t7c is the -g build of the research tree, whose plain build is
  the c3 image byte for byte): first offset of aud_arc / cop_tick / spr_tick in enter_one_cck.part.0:
    x1   aud_arc +0x468, cop_tick +0x738, spr_tick +0x7c8
    t7c  aud_arc +0x468, cop_tick +0x738, spr_tick +0x7c8      (x1's order)
    c1   cop_tick +0x480, spr_tick +0x510, aud_arc +0x720      (the sat image: the audio arcs behind the Copper and the sprites)
  The 50 regions where t7c's tick differs from x1's (295 / 299 instructions by attribution) are mostly blt_step, blt_line_pixel,
  apply_clock_bits, word_boundary and memset; bpl_ddf_window itself 10 / 16. (553 is the check's count of the same regions: each region
  counted at its longer side.) They are t7c's own reshape of the tick, not B's: base plus B alone (img-pB) and R0565 minus D (imgg-nod)
  read 24 against x1 (evidence/investigation/variants_sc1_vs_x1.txt). [Rework, B-1 (b): this paragraph labelled apply_clock_bits and
  word_boundary "B's CIA code", an attribution nothing measured. Fixed, not worked around.]
- The other texts (evidence/investigation/): three of them (t7, t7b, t7d) also give x1's block order back; t7c was chosen as the one
  with the smallest SC1 distance from x1 (553; t7b 604, t7 = t7d 713; the other texts 1,280 to 1,828; the noinline 2,589).


9. check_cck_structure.sh's VERDICT (D-A3.8 item 4)
---------------------------------------------------
- On the c3 F image, the strict form against the pinned base: SC0 PASS; SC1 DIFFERS (2,796 -> 2,800, 553 in changed regions); SC2 DIFFERS
  for six functions. Verdict: DIFFERS. In verify (--verify, report-only, exit 0): the compiler the pinned
  one, the base rebuilt to the pinned bytes (357b3311... / fdeaf99e...), the candidate (name r0563a3-f) a35006e5...; SC1 [DIFFERS] 2,796 ->
  2,800, 553 in changed regions; SC2 the same six [DIFFERS] and four PASS; "check_cck_structure: DIFFERS (REPORT ONLY, ...)"; its selftest
  PASS (the mutant now reads 619 instructions in changed regions at SC1; R0563 recorded 456 on its own tree).
- Consequence (D-A3.8 item 4 (f)): the sitting MUST carry the Spooky Town rule-L row on the c3 F image. The run sheet does
  (docs/gate4/run_sheet_2.md). The check's base does not move now.


10. VERIFY (a clean clone of db70243a, alone on the host)
---------------------------------------------------------
R0563's freeze invocation, as Gate 3 ran it: git clone --no-hardlinks of the repository, detached at db70243a, clean, the local Reference
tags present; cmake -DCMAKE_BUILD_TYPE=Release; flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build build-verify
-j3 --target verify; TMPDIR=/home/francesco/aminds-build/tmp. evidence/verify_summary.txt.
- ATTEMPT 1 (16:34-16:47): VERIFY_EXIT=2 at R0536's unit tests, T10 ("window at field 64 ... BAD") and T11 ((iii) "worker dead at 36834")
  FAIL - the known host-timing flake. No test had failed before it (32,815 [PASS] lines, none beginning [FAIL]; check_r0565_twins and
  check_d_addendum_equiv PASS in it).
  The host was NOT quiet: another session's R0546 flip-rule mutants and R0543's cores-default check started about 16:45 and were running
  at 16:47 (load 4.6). They are not mine and were not touched.
- R0536 RE-RUN ALONE: the first re-run (ctest -R ^smp_barrier_unit$, 16:47) was made while those jobs still ran, and FAILED again (T10
  "dead=0x4 ... BAD"); I record it, as it was not a run alone. Once the host was quiet (17:00, load 0.29, no process above 10 % CPU), the
  re-run alone PASSED in 7.8 s. [My first wait for a quiet host never ended: its pgrep pattern matched its own shell's command line. Seen
  and corrected; recorded.]
- ATTEMPT 2 (17:00-18:04), the same build tree, alone: **VERIFY_EXIT=0. 34,495 [PASS] lines, 49,450 lines, 0 lines beginning [FAIL]**
  (log sha256 begins 0a92fbc4c6bf7537, not committed). Gate 3's verify: 34,492. The +3 are exactly check_d_addendum_equiv.sh's three
  [PASS] lines; the twins check's D row was replaced in place. R0536 T10 and T11 PASS in it.
  Among them: the seven test_games_* in both trees; check_r0565_twins PASS; check_d_addendum_equiv PASS; check_reference_frozen "8aa205e5
  plus 8 correction(s)" and every REFGUARD; CS7; B12 (19 rules, 0 failed); R0541 mutate_cores; R0559 LOOP-SPLIT PASS and its selftest;
  check_cck_structure --verify DIFFERS (report-only, section 9) and its selftest PASS.
- The [FAIL] strings in the log (68) all sit inside mutant runners' KILLED lines or a scan's [info] text, as in every verify log since
  R0541; none begins a line.


11. THE SITTING (docs/gate4/run_sheet_2.md, in Italian)
-------------------------------------------------------
By the coordinator's instruction after boot 2 had been run: ONE boot, with one fallback row.
  kernel                         | nome log               | esito da verificare
  -------------------------------+------------------------+--------------------------------------------------------------------------
  kernel8-r0565-c3-f-spooky.img  | r0565_c3_f_spooky.log  | the one boot: Spooky Town to its end, menu closed; rule L
                                 |                        |   (lead_min_us >= -5,000 us) in EVERY window, t = 10 and t = 120 included;
                                 |                        |   throttled 0; "aw: fields=" 249/250; his word on slowdowns and crackle
  kernel8-r0565-c4-h-wb13.img    | r0565_c4_h_wb13.log    | fallback only: Workbench 1.3 to t >= 200, menu closed, board_compare PASS
                                 |                        |   (id db70243a); used only if he does not accept that c2's PASS counts
- Declared before the boot (the addendum's item 9 and the run sheet, completed by the rework, C-2): an INVALID boot (banner, card sha,
  FATAL, menu opened, truncated log, "aw: fields=" not 249/250) is repeated, not read; rule L in every window with throttled 0 AND his
  word of no slowdown and no crackle CONFIRMS the fix (for comparison: c1 -9,905 us at t = 10, x1 -2,545 us); rule L holding with
  throttled not 0 or a slowdown or crackle reported is NOT a confirmation, his to decide; t = 10 holding with another window failing
  supports the cause at t = 10 and reports a new failure (no freeze on it); t = 10 failing again REFUTES the inferred cause for t7c, the
  suspects then t7c's own residual reshape, the CPU-path reshapes (G, C, E and F) or a one-off, the controls a repeat of c1 or c3 and a
  research boot of imgg-nod (SC1 24).
- The board Oracle row: c2 (the Gate 3 code) read PASS over 10,720 fields (41fbbe16). It counts for t7c by D-A3.8 item 9's ARGUMENT (the
  host output identical, section 6), recorded as an argument, not a board measurement of the new code: his "2 avvii" becomes one, and that
  is his to confirm. Two differences from D-A3.8 item 9, stated to him beside c4's cost of one boot (C-3, the coordinator asks him): t7c's
  code has never run under a board Oracle, where D-A3.8's restored text had passed it in every release up to R0564; and Manifest section
  17.8 reads "Correctness under v2.x is measured, not argued", the board compared with "the same build".


12. DEVIATIONS, AND WHAT NEEDS THE OWNER
---------------------------------------
1. The addendum's text was written after his ratification of the approach. Its blind Gate 2 attempt 1 BLOCKED on B-1; revision 2 answers
   it (section 13). A second attempt, if the coordinator runs one, reads revision 2.
2. The sitting is one boot, not the two his question named (section 11); the argument that c2's Oracle counts for t7c is his to accept.
3. The test-authoring bug of section 3 (the macros' file), fixed before the commit.
4. The R0536 flake and the re-runs (section 10): one re-run under another session's load (failed), one alone (passed), then verify
   attempt 2 alone (passed); my waiting loop's self-matching pgrep.
5. My first replacement of the run sheet's fallback-row text did not match the table's wrapping and left the row unchanged; seen on
   reading it back and corrected (documents only).
6. The c4 config.txt's comment line predates c2's PASS (section 7); not rebuilt, since a rebuild at a new commit would change the H image's
   embedded id and its hash.
For the owner / the main session:
- The blind Gate 2 on docs/gate4/adr0026_a3_addendum.md, revision 2.
- C-3: his answer on c2's Oracle counting for t7c, or c4's one boot, recorded before the freeze.
- The one boot (run sheet). Nothing was delivered to /home/francesco/aminds-target-images/.
- At the freeze: the identity cmp again (the addendum's item 7), on the freeze commit and on the commit that lands on main; the
  structural check's base may move only by D-A3.8 item 4 (g) (ii), if the c3 row holds.


13. THE BLIND GATE 2 REWORK, ATTEMPT 1 (docs/gate4/gate2_d_a3_1_blind_review_1.md; the response docs/gate4/gate2_d_a3_1_response_1.txt)
----------------------------------------------------------------------------------------------------------------------------------
- B-1 (a) and (b), C-1, C-2, C-4 option (a), N-1 to N-5 applied to the addendum (revision 2; ADR-0026's copy regenerated from it and
  compared equal), t10_investigation.md, run_sheet_2.md and this record. C-3 is the coordinator's question to him; the texts state the
  two differences from D-A3.8 beside c4's cost.
- No src/ change: the image stays 8d83b210, the comment as written (C-4 (a): the addendum's item 5 says that "there" means the block
  order).
- New measurements for the rework (host only, from the investigation's ELFs and binary, nothing rebuilt):
  - check_cck_structure.sh strict, every variant ELF against x1's ELF (2ccb5582...): evidence/investigation/variants_sc1_vs_x1.txt. The
    reviewer's figures reproduce: pB 24, nod 24, pD 1,813, vall 1,827, t7c 553, t7b 604, t7 = t7d 713, t5 (noinline) 2,589; A, C, E+F, G
    alone 0. The investigation's "21, B's only" was one side of its DWARF count (regattr.py nod: 14 regions, 17 / 21), not the check's.
  - The block order of every variant from its attr-* file: evidence/investigation/block_order_vs_x1.txt.
  - N-3: wc-t7c (work_count with the t7c library) over all 18,500 fields of Spooky Town (76 s; its first 1,000 fields equal
    wc-t7c.out): at field ends an enabled audio channel has AUDxPER < 100 only in fields 313-391 (DMA switched off during 392); elsewhere
    the smallest enabled period is 113. evidence/investigation/wc-t7c-18500.audio.txt (the audio columns; the full output's sha256
    2c942595..., not committed). AUDxPER is already 1 from field 109, with the channels' DMA off at every field end until 312.
- C-1: the investigation's evidence, 53 small text files plus README.txt and SHA256SUMS, in evidence/investigation/: the attr-* files,
  wc-base/new/t7c.out, the thirteen edit-*.py (t7c, the ten other texts, the noinline probe t5 and the nod control), the tools, work_count.c, ddf_equiv.c. No image,
  ELF, *.dis listing, DWARF line table, ROM or ADF byte. variant.sh and dvar.sh are marked in README.txt: they call the deleted
  /home/francesco/aminds-build/r0563-a3-invest/sdiff.py and cannot be re-run as written (their SC1 reading is reproduced by the check).
- N-5: the row R-CCK-TEXT-STEER added beside R-IPL-STAMPS in SIMD_PATHS_MILESTONE_STATE.md.
- N-4: the c4 config.txt comment line is declared (section 12 item 6, and the run sheet).
- Nothing was done on the board; /home/francesco/aminds-target-images/ was not touched (he may be booting c3).
