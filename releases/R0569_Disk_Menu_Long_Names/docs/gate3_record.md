R0569 - GATE 3 RECORD: tests and implementation (the Disk Menu's long file names)
=================================================================================

Date: 2026-11-23. Branch r0569-gate0, work tree /home/francesco/aminds-build/r0569-gate0-wt.
Model: Sonnet 5.5 (the Gate Model Policy; no escalation). Authority: ADR-0086 Amendment A2 and specs/long_names.txt, RATIFIED
2026-11-23 by his answers (docs/gate0/risposte.md, "a: tutte raccomandate (Recommended)").
Status: GATE 3 DONE on the host. Nothing was done on the board; no image was built for delivery. The release is NOT frozen.

1. Commits (all pushed to origin/r0569-gate0)
  3716e09c  Gate 1 and Gate 2: A2 text, spec, Release Document, notes on every 63/64 passage, register rows, self-review
  59c495aa  tests first (they FAIL on the base: docs/gate3/base_run)
  939e18d7  the code: one constant, one line, comments
  a291703b  verify's own echo line had an apostrophe (see section 7); the commit the final verify ran on
  (next)    this record and the stamp of "text at commit 3716e09c"

2. What changed in src/ (git diff 59c495aa 939e18d7 -- src)
  am_disk_select.h: AM_DISK_SELECT_NAME 64u -> 256u; comments (A2.1's reason, 65,536 B, 256 characters).
  am_disk_menu.c:   one line: dm_put(out, AM_DM_NAME_COL, name, AM_DM_COLS - AM_DM_NAME_COL) -> dm_put3(out, "  ", name, ""), and a comment.
  No other src/ file. No _Static_assert in src/ (the tie is in the test). No new function, member or include.

3. Tests first, failing on the base (docs/gate3/base_run/, run at 59c495aa with src unchanged)
  T-LN-CAT   build fails (the _Static_assert tie); with -DR0569_SKIP_TIE 27 of 320 runtime checks FAIL
  T-LN-LOOK  11 of 24 FAIL (cell 79 unmarked; his card's 28 entries, not 31)
  T-LN-SWAP  failures from the first section on (the three titles not entries, the load asked for 'B.ADF')
  T-LN-FAT   the catalogue holds 0 of 4, 4 refused
  R0564 test_dm_catalogue (3 FAIL) and test_dm_swap (1 FAIL), amended where the assertions live; test_dm_menu passes on the base
  (the added 78-character check is a regression guard on a row R0564 already drew whole).
  After the code: T-LN-CAT 320/320, T-LN-LOOK 24/24 (24.6M rows compared against R0564's composer, 0 differ), T-LN-SWAP 20/20, T-LN-FAT 38/38,
  T-CAT 279/279, T-MENU 100/100, T-SWAP 71/71, R0479's disk_select unchanged and passing.

4. Mutants (docs/gate3/mutants_out.txt): 20 of 20 runs killed (M1-M17; M1-M3 twice: the tie's build error, and the runtime assertions alone).
  The unmutated copy passes first. M7 (sort key 64 bytes) is killed by a crash. Hand-made M2 against T-LN-SWAP and T-LN-FAT:
  docs/gate3/mutant_swap_fat_by_hand.txt (both fail). Two Gate 3 test fixes: M8 first survived in design (the compare fell back to a
  byte-exact order that agreed), so T-LN-CAT d uses 'a' against 'Z' at character 101 and 255, where only the case-insensitive pass orders them.

5. The check_cck_structure.sh reading (D-A3.8 item 4; report-only, read by me from its --verify output)
  Command: CCK_ROOT=<this tree at 939e18d7's code> CCK_BASE_CACHE=/home/francesco/aminds-build/r0566-cck-cache CCK_J=2
  bash releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh --verify   (log: /home/francesco/aminds-build/r0569-cck-verify.out)
  The base rebuilt-or-cached to the pinned bytes (8d83b210..., ELF cf3d89b7...). Candidate F image de5a6761..., ELF f24acb40...
  SC1 enter_one_cck.part.0: SAME STRUCTURE (2800 instructions, 539 internal branches equal). SC2: all nine functions SAME STRUCTURE.
  SC3 (information): guest_run_kickstart.constprop.0 and am_bus_cpu_cycle same; ks_field.lto_priv.0 1796 -> 1800 instructions.
  Last line: "check_cck_structure: PASS".  READING: SAME.
  Consequence by A2.6 / his D3 (a): no Spooky Town row; the board row rides on R0567's S1 boot, provided R0569 is stacked into S1's image.
  (The code between 939e18d7 and a291703b differs only in CMakeLists.txt's verify echo; the image inputs are the same.)

6. The .bss map (computed, not rebuilt)
  Base ELF (r0566-cck-cache, the pinned base): g_disk_select.lto_priv.0 at 0x36f4e0, size 0x400c (nm -n -S). With the constant at 256,
  sizeof(am_disk_select_t) = 12 + 256 x 256 = 0x1000c (T-LN-CAT asserts 65,548), so every later .bss object (g_disk_medium 0x3734f0,
  g_disk_io 0x44f500, g 0x60ac78, ...) moves by exactly 0xC000. The candidate's ELF was built by the check inside a scratch directory it
  deletes; its map was not kept. Not measured on the candidate: that is a stated limit.

7. Full verify (AT-6), on a clean clone of a291703b, alone, under flock -x /home/francesco/aminds-build/.timing.lock
  /home/francesco/aminds-build/r0569-verify (git status empty), cmake -DCMAKE_BUILD_TYPE=Release, nice -n 19 cmake --build build-verify -j3 --target verify.
  RESULT: VERIFY_EXIT=0 at the attempt that ran to the end (attempt 4; 12:30:05 - 13:31:30), 49,510 log lines, sha256
  754aa6abe9ee1a339ff6db261c15e8e5c278e927dca69fb22f947ae0a8d7ef78 (/home/francesco/aminds-build/r0569-verify4.log, outside the repository).
  It runs T-LN-CAT, T-LN-LOOK, T-LN-SWAP, T-LN-FAT, R0564's tests, check_component_observation.sh and T-ID's checks as in verify; goldens unchanged;
  no host-timing test (R0536 T10/T11, R0541 T-WAKE-LAT) failed, so no re-run or watch was needed.
  WHY EARLIER ATTEMPTS WERE REPEATED (all four were at head code of this release):
   1. Attempt 1 (07:04-07:24, at 939e18d7): VERIFY_EXIT=2 in R0541's mutate_cores.sh selftest: "identity: T-QUEUE build-fail", "no rule to make
      libaminds_machine_cores.a". That script builds in the fixed scratch directory $TMPDIR/r0541_mutate; another session's run on the same shared
      TMPDIR clobbered it (the failures were a vanished scratch tree, not a test). The same script run alone under the lock: 26/26 killed, rc=0.
      Not a defect of R0569; I cannot prove the other session, only that the failure is a scratch-directory one and does not reproduce alone.
   2. Attempt 2 (07:38-08:23, same tree): VERIFY_EXIT=2 at "/bin/sh: Syntax error: Unterminated quoted string": MY OWN DEFECT. The CMake verify
      command I added had `COMMAND ${CMAKE_COMMAND} -E echo "Running R0569 the Disk Menu's long names ..."`; the apostrophe broke the shell.
      Fixed in a291703b (the apostrophe removed). Everything before it in verify had passed.
   3. Attempt 3 (08:23 at a291703b): suspended and lost when the machine was needed and then rebooted; no result.
   4. Attempt 4 (12:30-13:31 at a291703b): VERIFY_EXIT=0.

8. Deviations
  - The Gate 0 outline's _Static_assert in src/ became a test (A2.1, Revision log): the code is exactly one constant, one line, comments.
  - R0564's test_dm_swap.c gained a recorder of the name the fake card is asked for (harness addition); test_dm_menu.c's name array 64 -> 80.
  - The mutant runner builds T-LN-CAT and T-LN-LOOK only; SWAP and FAT have a hand-made mutant (section 4).
  - The .bss map is computed (section 6).
  - I read logs/r0565_c1_f_spooky.log, in /home/francesco/projects/Aminds, read-only, for the 31 names (tests/host/data/card_31.inc); nothing there was touched.

9. Open for the coordinator / him: nothing new. D3 (a) branch is open: R0569 rides on S1 if it is in S1's image before that image is built.
