R0571 - Gate 3 record (External Drives P2: DF1-DF3 on the board and /aminds/drives.txt, behind AMINDS_EXT_DRIVES, OFF by default; host only,
zero sittings)

Model: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent; Gate 3 on Opus by rule 13 (the coordinating session's
decision at Gate 0: the board chooses the machine's profile at run time from a file read before composition). Date: 2026-11-25.
Authority: ADR-0092 revision 2.1 and the specification revision 2.1, RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"), with W1
"a: tutti entro il campo (Recommended)", C-3 "a: si caricano comunque (Recommended)", X1 "a: niente menu fino a P3 (Recommended)"
(docs/gate2/risposte.md, at 14beab0c).

======================================================================
0. WHERE, AND THE ORDER WITH R0568 (ADR-0092 D13.3)
======================================================================
Worktree /home/francesco/aminds-build/r0571-gate0-wt, branch r0571-gate0. origin/main (f7e2a83e: R0570 FROZEN and merged, ADR-0091, Roadmap
v2.4) was ALREADY CONTAINED in r0571-gate0 at 14beab0c (git merge-base --is-ancestor origin/main HEAD): no merge was needed, none was made.
B = f7e2a83e. R0568 (Native USB P3, r0568-gate0) waits for a board sitting, so R0571 is ready first: ADR-0092 D13.3's inversion applies ("If
R0571 were ready first, the order inverts and R0568 rebases; integration stays serial either way"). The two shared edits were made against
main's current text: tests/check_flip_mbox.sh P2_CALLERS and BOOT gain ks_xd_boot_stop after R0567's usbp_prop; ADR-0084 D3.5 gains R0571's
placed text after ADR-0089's. R0568 rebases on them at its own merge (it rewrites the same two lines and amends the same list), and meets
R0571's hunks in src/hal/rpi4/CMakeLists.txt beside R0570's option block (its after-:832 hunk) and the new target_sources after the
executable (placed after :980, away from R0568's :988 hunk). R0568's branch was read once, for its hunk positions in that file only
(git diff --stat/hunk headers); it was not built on and not edited.

======================================================================
1. COMMITS (each pushed to origin r0571-gate0)
======================================================================
caa0632f  Gate 1 placement: docs/adr/0092-external-drives-board.md (to be renamed .md), the Amends rows in place (ADR-0059 A4, ADR-0070 A2,
          ADR-0071 A1, ADR-0084 D3.5 placed text; annotations in ADR-0068 A2, ADR-0091 D2.4 and D3.4, ADR-0020 D1, ADR-0086 D7.2 and D7.6;
          R0570's Gate 0 record's dated note), the Release Document, the state file (stale "Where it stands" fixed by a dated note; R0571's
          register rows). Script: docs/gate1/place_adr0092_script.py.txt (with its recorded fix of the ADR-0020 note's position).
3f247423  tests first: T-CFG, T-STOR (+ make_xd_images.sh), T-BOOT (check_xd_boot.sh), T-PON/T-SWAP-XD/T-W1 (test_xd_driver.c +
          extract_xd_driver.sh), xd_off_view.py; docs/gate3/tests_on_base.md (on B the C tests do not compile, the extraction finds no XD
          block, check_xd_boot fails ten rows).
b496aa5c  the code (section 3) and the checks amended where they live (section 5).
2a9b0335  the ROM-reading programs and scripts (xd_life_r0571.c, test_xd_hash.c, rx_r0571.sh, bss_hotloop_r0571.sh, build_identity_r0571.sh,
          mutate_r0571.sh), one more driver case (X25), CMake registration (DISABLED, run by name).
cc9506e0  two test-authoring fixes (T-HASH's capture rewrite, T-RX's X2) and the run records.
(later)   the records of T-BSS/H1, the identity, the mutants and the verify; this record.

======================================================================
2. THE TESTS OF SPEC 13 (host; no sitting)
======================================================================
13.2 T-CFG      test_xd_config: 257 checks, 0 failures - every accepted form, every refusal of 2.4 with its code, line and text, the 4,096
                boundary, a500_pal on refusal, a pure function.
13.3 T-BOOT     check_xd_boot.sh: 16 rows PASS (B1-B6 in the XD and default views); on B: FAIL (ten rows; tests_on_base.txt).
13.3a T-LIFE    xd_life_r0571 life, Kickstart 1.3, 200 fields: (i) forward self-test/shutdown then each of the four PAL objects, (ii) reverse
                df1_df3/shutdown then am_machine_init: every one of 62,495 barriers equal to a fresh composition's, five lifetimes PASS
                (docs/gate3/life_record.md).
13.4 T-STOR     test_xd_storage: 51 checks, 0 failures, on four FAT32 images built by script (synthetic payloads): records, identity, read.
13.5 T-PON      test_xd_driver (the board's own text extracted): DF1 present/absent/load-fail/insert-refused/in DF0 (exact and case
                variant)/in DF1; C-3 a (DF0's load failing and its insert refused leave DF1 loaded); the profile unchanged; DF0's lines equal
                the DEFAULT view of the same extracted ks_storage_load (four cases).
13.5a K-DF1ONLY recorded, not asserted (docs/gate3/df1only_record.md): a500_pal_df1, DF0 EMPTY, the Workbench 1.3 diskette in DF1, 6,000
                fields: DF1 identified at field 104 (its 34 select falls all in that burst), NEVER selected again, no step, no track read,
                its CHNG* never cleared; DF0 empty; the frame hash last changed at field 207 (stable for the remaining 5,793 fields: Kickstart's
                insert-a-disk screen, by the hash's stability, no pixel); free memory 975,656 bytes (chip 476,944, other 498,712) from field
                1,000 to 6,000. So, on this model, Kickstart 1.3 does not boot from DF1 with DF0 empty and does not read it: C-3 a's cost is a
                DF1 diskette that sits unused until DF0 gets one. [MODEL]
13.6 T-SWAP-XD  test_xd_driver: one countdown (a DF1 request during DF0's refused, nothing ejected); the gesture on DF1's image refused before
                any eject, current restored, ks_disk_swap not called, g_df0_drive unchanged; identify failing refused; the gesture on an image
                in no drive: today's lines; a DF1-targeted swap: df1 lines, eject, insert at +100, /KBRST inside, nothing written while empty,
                DF0's current and drive word untouched; a DF0 gesture and a direct DF0 call during DF1's countdown refused with no D6 restore;
                a refused DF1 insert and a DF1 EMPTY_LOAD never reach DF0's word.
13.7 T-W1       test_xd_driver: DF0's and DF1's tracks committed in one field both on the fake card in that field, DF0's first; a DF1 write
                failure pending while DF0's commit lands, retried on DF1's own cadence. test_xd_driver total: 88 checks, 0 failures.
13.8 T-HASH     test_xd_hash (R0522's T3 harness included unchanged, two hooks): PASS over 131 fields (13,259 script events) with the DF1
                ADF; another DF1 ADF REFUSED; DF1 ADF omitted REFUSED; [XD] naming a500_pal_df1_df2: FAIL at field 0 (F-HASH-PROF); an
                inconsistent [XD] line REFUSED (docs/gate3/hash_record.md). board_compare.sh --selftest: 30 of 30 (20 R0542 cases unchanged
                plus 10 XD cases).
13.9 T-RX       rx_r0571.sh, 300 fields: X1 frame/audio equal to a field-0 script insert; X2 the first barrier holds DF1 (F-RX); X3 the
                manifest's DF1 line; X4 exit 2 outside the profile; X5 refexport_xd (a500_pal) = refexport_new byte for byte.
13.10 T-BSS/H1  bss_hotloop_r0571.sh: see docs/gate3/bss_record.md (section 6).
13.11 mutants   mutate_r0571.sh: see docs/gate3/mutants_record.md (section 7).
13.1 identity   build_identity_r0571.sh: see docs/gate3/identity_record.md (section 8).
13.12 verify    see docs/gate3/verify_record.md (section 9).
Also: xd_off_view.py --check (spec 1.1): every edited src/hal and tools file's AM_EXT_DRIVES OFF view equals the base's OFF view (12 files
PASS; two new files). Registered as ctest r0571_off_view, not in the verify (it guards this release's diff against B, as R0570's
check_xd_hunks.sh did; to be retired at the freeze).

======================================================================
3. THE CODE (ADR-0092; every src/hal line inside #ifdef AM_EXT_DRIVES, #else keeping today's text)
======================================================================
- src/hal/am_xd_config.c, include/aminds/am_xd_config.h: the parser (D2.3-D2.5), its profile mapping and its refusal texts; calls nothing.
- src/hal/rpi4/am_storage_rpi4.{c,h}: struct am_storage_rec rec[4] and g.r (D4.1, its size asserted, 14,104 B); am_storage_load_rec,
  am_storage_write_sectors_rec, the unit-less entries record 0; CONV-SD8 words set/reset by record 0 only; am_storage_identify (open_read,
  size, FFOBJID.sclust, close; no data, no record); am_storage_rec_identity; am_storage_read_config (one f_read, ABSENT, SIZE); codes
  AM_STORAGE_ERR_ABSENT "absent" and AM_STORAGE_ERR_NO_IDENTITY "no-identity". The record arms were made by a script
  (docs/gate3/xd_storage_arms.py.txt, revision 2: brace-balanced arms) and the hand part by docs/gate3/xd_storage_hand.py.txt.
- src/hal/am_disk_io.c, include/aminds/am_disk_io.h: `uint8_t unit; /* [machine] */`, am_disk_io_init_unit, the _unit machine calls.
- src/hal/rpi4/main.c (docs/gate3/xd_main_edit.py.txt): the XD statics and adapters after g_ks_card; ks_xd_boot_stop (the verbatim first part,
  the configuration, the [XD] line, the setter, `[XD] boot stop=<n>us`) and ks_xd_poweron (6.1) before THE LOAD STOP; ks_storage_load's first
  part compiled out, its start time at the first remaining statement, the wiring of DF1..DFN, ks_xd_poweron after DF0's path on all three
  exits (C-3 a), DF0's identity; ks_disk_swap with the target drive (its signature an #ifdef pair), every DF1-DF3 print tagged, g_swap_unit at
  the arm, the identities, the 7.2a guards; ks_xd_gesture_refused and ks_xd_pending_restore; ks_swap_boundary on the pending target;
  ks_xd_field_tail after DF0's publication and persistence; the boot stop's call in the Kickstart block; the size assertions' XD arm
  (5,099,392 with AM_CORES, 1,524,704 without).
- src/hal/rpi4/guest.{c,h}: guest_set_machine_profile (a stage setter) and the composition with it.
- src/hal/am_input_record.{c,h}: am_inrec_bm_format_unit.
- tools/refexport: --adf-df1..3 (refexport_xd only); the manifest's `adf df<K> sha256 <hex> medium_id=<16 hex>`.
- tools/board_compare.sh: xd_step (both [XD] forms, drive order, count, fnv), REFEXPORT_XD, the replay's arguments as an array, 10 self-test
  cases; a capture without [XD] takes today's path, extra ADFs refused.
- src/hal/rpi4/CMakeLists.txt: R0571-1, the refusal with AMINDS_DISK_MENU (X1 a); the parser's source under the option.
- tools/check_rpi4_boot_image.sh: the bound's XD term (9.1) and the routes read in the image's own view (11.5).

======================================================================
4. FINDINGS
======================================================================
MECHANICAL, RECORDED (the smallest reading consistent with the ratified text; no rule changed):
 M1  ks_swap_boundary takes no unit argument: it acts on g_swap_unit, the countdown's target (D7.1: "act on the target unit's instance");
     ks_disk_swap takes the unit (7.2).
 M2  The incoming identity at the arm is the record's first cluster after the load (am_storage_rec_identity), not a value carried from the
     gesture's identify (7.3); equal by D4.3's definition, and it keeps am_storage_identify at exactly the two sites 11.5 pins.
 M3  g_xd_ident is also cleared at a refused boundary insert (D7.2: "0 when empty"; 7.3's list does not name that case).
 M4  The boot stop prints its own duration (3.3) on a new line `[XD] boot stop=<n>us`; no format was given.
 M5  The parser's source is added by target_sources after add_executable: the option's block (:839-841) precedes the target, where 1.2
     placed it; the menu's and the probe's pattern.
 M6  A request refused while another drive's countdown runs prints the PENDING drive (D7.1a) in 7.5's form (`[R0529] df<K> ...`); with DF0
     pending, DF0's line is today's byte for byte, whatever drive asked.
 M7  board_compare.sh pairs the i-th extra ADF with the i-th `[BM] df<K>` line (in drive order); the usage names them DF1_ADF... by position.
 M8  The boot stop's call stands right after `int ks;` (after both inits succeed, before the sinks and guest_set_present_log): its first
     place, between the sink lines and guest_set_present_log, broke tests/check_flip_mbox.sh --selftest's plant anchor.
 M9  mmu.h's figure comment (9.2) is NOT annotated: mmu.h is outside spec 1.4's declared regions and is pinned by check_smp_barrier B12 through
     R0565's declared patch; the XD figures are stated at main.c's assertions.
 M10 Text-reading checks see both branches of a conditional (K2). Amended where they live, each keeping its default-image verdict:
     check_fatfs_call_sites and check_r0463_line_spelling count per view of AM_EXT_DRIVES; check_component_observation reads the default
     view for rows (1)-(18) and the XD view in a new row (19); check_rpi4_boot_image reads main.c in the image's own view;
     r0542_frozen_view.py gains a fourteenth layer (the AM_EXT_DRIVES OFF view of the five src/hal/rpi4 C files, and R0571's declared patch
     of the board CMakeLists), check_cores_default CD1 a twelfth layer, CD4 the XD arm; check_smp_barrier B12's pins moved
     (docs/gate3/repin_b12.py.txt); R0529's and R0564's extractors start at an `#ifdef AM_EXT_DRIVES` line directly above a signature.
     The record arms of am_storage_rpi4.c were first unbalanced (an arm opening a brace the arm did not close), which broke every union-view
     parser (check_cores_board_structure among them): regenerated balanced (revision 2 of the arms script); guest.c's arm likewise.
 M11 The gesture's identify site is ks_xd_gesture_refused, a helper called from the gesture block ("the gesture block", 11.5).
 M12 Mutant X25 would be masked on the gesture path by ks_xd_pending_restore (the end state is the same); a direct ks_disk_swap call during
     DF1's countdown was added to T-SWAP-XD so X25 is observable.
 M13 F-RX (13.9): the exporter's script cannot express "before the first step" (its earliest event is applied at the first step boundary,
     E 0 0 20, before the first barrier). T-RX asserts what holds: frame and audio equal to the field-0 script, the first barrier already
     holding DF1 and differing from the script form's; the equality with the board's order is T-HASH's PASS.
 M14 F-HASH-PROF (13.8): a capture whose [XD] line names a500_pal_df1_df2 is self-consistent, so the tool replays it and answers FAIL at field
     0 (exit 1), not REFUSED; REFUSED is the answer to an inconsistent [XD] line (also tested). T-HASH asserts "not PASS" for the former.
 M15 tests/check_r0562_instrument.sh (R0562's release-local check, not in the verify) FAILS on B itself (P3c/P3d compare with `git merge-base
     HEAD main`, meaningful only on R0562's branch): pre-existing, untouched.
 M16 The tests' record of the pre-code tree prints sed's exit after a pipe; those lines were removed and a note added (tests_on_base.txt).
HIS TO DECIDE (none blocks Gate 4; each is information he may act on):
 H1  F-WB (T-STOR S5): the write-backs are record 0's (4.2) but the path is single and set by each call (4.1) and they take no name, so after a
     load into DF1-DF3's record, record 0's am_storage_writeback / _span opens the last-loaded file and guard 1 refuses it (nothing is
     written to either file). They are unreached from the Kickstart image (main.c :2745-2756) and host-tested only. If he wants them usable
     after a DF1 load, record 0 would keep its own path (one more field than 4.1's list); otherwise the refusal stands, safe.
 H2  K-DF1ONLY's answer to C-3 (a)'s unknown: Kickstart 1.3 on the model neither boots from nor reads DF1 while DF0 is empty (6,000 fields).
     C-3 a stands as he chose it; the cost is now known.

======================================================================
5. THE CHECKS AMENDED WHERE THEY LIVE (ADR-0092 D11; spec 11), each with its mutant (section 7)
======================================================================
tests/check_flip_mbox.sh (P2_CALLERS, BOOT + ks_xd_boot_stop; --selftest every row as declared; C2) - tests/check_fatfs_call_sites.sh (per
view; f_read 2 in the XD view, its reason in the header; C1) - tests/check_component_observation.sh (the default view for rows 1-18, row 19
the XD view; C3) - tests/check_board_hash.sh (10) (the XD inserts, the [BM] df<K> emission; X17) - tools/check_rpi4_boot_image.sh (9.1's
bound, the routes in the image's view; X20, X28, X28b, X28c, X29) - tools/check_r0463_line_spelling.sh (per view, clause 7 the XD view; X30)
- tests/check_cores_default.sh (CD1's twelfth layer, CD4's XD arm; C4) - tests/r0542_frozen_view.py (the fourteenth layer) -
tests/check_smp_barrier.sh B12 (pins) - tests/check_audio_lazy_structure.sh (d) (main.c's five size assertions) -
releases/R0567_USB_Board_Probe/tests/host/check_usbp_structure.sh (a) (R0571's layers off first) - R0529's and R0564's extractors (an XD
signature pair) - R0543's mutate_default_flip.sh (two anchors, R0571's declared directory; 76/76 killed) - R0536's mutate_smp_bar.sh
(R0571's declared directory; the runner fails on B too, M17) - xd_off_view.py (spec 1.1; C5). R0463's check_r0463_clauses_bite.sh: its
patterns still match (11.7: not amended).
THE PRE-SCAN (before the full verify, R0570's lesson): the verify's 112 tree-reading scripts run one by one; real failures found and fixed:
R0541 off_preprocessed_identity / check_cores_structure CS7 (the parser header now wholly under AM_EXT_DRIVES), R0567 check_usbp_structure
(a), check_audio_lazy_structure (d), R0543 mutate_default_flip (anchors, directory), mutate_observation_7d (the view's die). Eleven other
flagged lines were false positives of the pre-scan's grep (a [FAIL] inside a killed mutant's line, exit 0); clx_v21.sh needed a target the
partial host build had not built.

======================================================================
6. T-BSS AND H1 (spec 13.10; docs/gate3/bss_record.md, first run bss_record_run1.txt)
======================================================================
First run (cc9506e0): the XD board-hash image did NOT compile (ks_xd_tag unused there, -Werror) - a real defect of the code, fixed at
18d34f01 (ks_xd_tag under #ifndef AMINDS_BOARD_HASH). Second run (18d34f01): T-BSS PASS - the XD F image (.bss 18,371,264 B; g_machine
5,099,392; bound [5,099,392, 20,196,932)), the XD image without the cores (1,524,704), the XD board-hash image, the refusal with the menu on
(X1 a, the message saying what to type), check_rpi4_boot_image.sh passing on the XD F and the base's script FAILING on it at .bss (bound
12,001,904: the bound is what moved), _stack_top inside RAM; the XD statics' sizes recorded (g_xd_io 5,449,344 B, g_xd_medium 2,703,372 B).
H1 (information only, -DAMINDS_DISK_MENU=OFF in both builds): enter_one_cck.part.0 2,803 lines in the default F, 3,129 in the XD F (4,346
differing); am_bus_cpu_cycle, am_bus_instruction_boundary.constprop.0 and the two small enter_one_cck clones the same length, their lines
differing (addresses and layout). The obligation stays P3's (R-XD-HOTLOOP).

======================================================================
7. THE MUTANTS (spec 13.11; docs/gate3/mutants_record.md)
======================================================================
Final full run at 82235eba: 39 run (X1-X31 without X27b, plus X28b, X28c, X19b, and C1-C5), 38 KILLED, X19 SURVIVED; X19h (b22f0e75):
SURVIVED. X27b does not apply (C-3 b was not chosen).
X19 ARGUED EQUIVALENT (spec 13.11 allows it): the edit steps the machine once before refexport_xd's DF1 insert. The insert's effect on the
machine (the drive's medium, CHNG*, medium_id) carries no time stamp, and Kickstart 1.3's first step (its reset code, before any disk or CIA
access) neither reads nor writes the drive; so the state at every barrier is the same. Evidence: T-RX passes on it (the first barrier and
every F line equal) and T-HASH passes on it (X19h: every barrier of 131 fields equal to the board-order harness's). The order "between the
reset and the first step" (ADR-0061 D6) is kept by the code; it is unobservable on this input. X19b (the insert after 200,000 steps) is
KILLED by T-RX, so the test does see an insert made later.
The first runs (recorded): at 6dd584f1, 38 run, 33 killed - the runner did not print its BUILD FAILED and NOT APPLIED rows (fixed); X13's edit
left `prev` unused, a compile failure, not a kill (fixed: (void)prev); X16 and X26 broke the extraction's anchors (the tail is now taken
whole after the request block; ks_dm_apply by its definition line); C5 ran xd_off_view.py in a scratch tree with no git history and the
check called main.c "new" (fixed: XDOFF_GIT). Each defect was the test's, not the code's.

======================================================================
8. THE IDENTITY (spec 13.1, acceptance 1; docs/gate3/identity_record.md)
======================================================================
build_identity_r0571.sh f7e2a83e 6dd584f1 (R0570's script by citation, plus P-3; it never reads the delivery directory): PASS, 28 rows.
F kernel8.img cmp-identical at B and R, 955,620 B, sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a = the shipped
kernel8-r0569-shipped.img's (I1); F's ELF, H (kernel8.img and ELF) and the boot kernel cmp-identical; the 12 machine objects identical raw;
refexport and refexport_new identical after objcopy --strip-debug -R .note.gnu.build-id (raw differs: the build-id); check_rpi4_boot_image.sh's
output on F identical (57 lines, 41 PASS, 0 FAIL). The commits after 6dd584f1 change only releases/R0571_External_Drives_Board/tests,
its records and the mutation runner (git diff 6dd584f1 HEAD -- src include tools CMakeLists.txt tests: see section 9).
======================================================================
9. THE FULL VERIFY (spec 13.12; docs/gate3/verify_record.md)
======================================================================
One attempt, on a clean clone of 110dedeb (the commits after it are records only), alone under the lock: QUEUED/START 2026-11-25 14:10:52,
END 15:49:04, VERIFY_EXIT=0; 34,941 [PASS], 0 [FAIL] at a line start, 2 [SKIP] by design (S1, B14). Against R0570's freeze verify on main
(34,908): +33, R0571's own block 19 and the amended checks 14 (itemised in the verify record). No flake rerun was needed.

======================================================================
10. STATE AT THE END OF GATE 3
======================================================================
Gate 3 DONE on the host, 2026-11-25: every test of spec 13 passes, 38 of 39 mutants killed and X19 argued equivalent (with X19h), the
identity PASS (F = kernel8-r0569-shipped.img's sha256), the full verify VERIFY_EXIT=0. Nothing on the board; no image delivered; the shipped
image stays kernel8-r0569-shipped.img. Next: Gate 4 (Sonnet), the host acceptance; then Gate 5 under rule 4 - R0571 merges first, R0568
rebases (D13.3 inverted); R-XD-FATFS (the FatFs known-problems page re-read) is owed before the freeze; ctest r0571_off_view is to be
retired at the freeze (it compares with B). Records to convert from .txt: this file and docs/gate3/*.txt (the *.py.txt scripts are kept as
script records, R0568's practice); docs/adr/0092-external-drives-board.md.
