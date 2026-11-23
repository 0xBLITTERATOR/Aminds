R0566 - GATE 3 RECORD: TESTS AND IMPLEMENTATION (P1 of Native USB Input: the move of the portable units to src/hal/usbhid/)
=============================================================================================================================

Date: 2026-11-22. Branch r0566-gate0, work tree /home/francesco/aminds-build/r0566-gate0-wt.
Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent, by his Q10 a (Opus at Gates 2-3 of
P1-P3); the Release Document's model decision, decided once at Gate 0. No fallback observed.
Authority: ADR-0034 Amendment A2 and ADR-0088, RATIFIED by Francesco 2026-11-22 ("a: ratifico (Recommended)"; to D3 and D4
"a: D3 a, D4 a (Recommended)"; docs/gate0/risposte.md, Ratification; texts at 463b4ec4); the spec specs/usbhid_move.md, revision 2
with Gate 2 attempt 2's conditions C2-1..C2-4 applied (9c664c09).
Base: B = 4e700201 = r0566-gate0 with origin/main 41351761 merged in (at 50b54669) plus the ratified texts. main has not moved
since (R0565 has not frozen), so B is "main at this time, merged into the release branch" (spec 4).

Status: GATE 3 DONE at the host layer. Every acceptance row Gate 3 produces evidence for passes (table below). Nothing was done on
the board; nothing is prepared for it (AT-9: zero sittings). The release is NOT frozen: Gate 4 (Opus, rule 13) reads this evidence,
and Gate 5 is a separate, explicit step.

-----------------------------------------------------------------------------------------------------------------------------
1. Commits (in order; all pushed to origin/r0566-gate0)
-----------------------------------------------------------------------------------------------------------------------------
  4e700201  AT-1: the ratified texts placed. docs/adr/0034-...md gains Amendment A2 (RATIFIED 2026-11-22, revision 2; the text
            below its status paragraph is the draft's at 463b4ec4, unchanged); docs/adr/0088-native-usb-input-sources.md (new,
            RATIFIED 2026-11-22; the draft's text below its status line); docs/guides/GATE0_RESEARCH_PROTOCOL.md, D3 a: the
            one-sentence pointer of ADR-0088 Amends row 4, after the disk-format extension. No code.
  0e772274  THE CODE COMMIT (= R): the 24 renames, the two comment lines, the four build/check files, the row (d) amendment, the
            standing check, the identity script, the sweep record (section 2).
  5f063bbd  build_identity_r0566.sh: three test-authoring bugs fixed (section 6). No image, unit or check changes.
  e48c6974  the records docs/gate3/identity_record.md (the identity proof, PASS) and docs/gate3/check_usbhid_move_out.txt.
  (next)    the records docs/gate3/verify_record.md and this file, docs/gate3_record.md.

-----------------------------------------------------------------------------------------------------------------------------
2. What changed (the code commit 0e772274; git diff -M --name-status 4e700201 0e772274)
-----------------------------------------------------------------------------------------------------------------------------
Renames (24; 23 at R100, am_hid_report.h at R098), by git mv, spec 1.1; line counts at the base equal spec 1.1's table (the
ten .c 286/89/188/19/103/160/140/28/26/206, the ten .h 735 in all, the tests 724/252/245/120):
  firmware/rp2040/src/am_<unit>.c      -> src/hal/usbhid/am_<unit>.c    (ten)
  firmware/rp2040/include/am_<unit>.h  -> src/hal/usbhid/am_<unit>.h    (ten)
  firmware/rp2040/tests/test_*.c       -> tests/hal/usbhid/test_*.c     (four)
  for <unit> in hid_descriptor hid_mount hid_report hostmap kbd_state keymap mouse_report packetizer pad_quirk pad_report.
  firmware/rp2040/ keeps src/main.c, include/tusb_config.h, CMakeLists.txt; firmware/rp2040/tests/ no longer exists.
Comment lines (spec 1.2, 1.3), the line count kept:
  src/hal/usbhid/am_hid_report.h:61   "beyond firmware/rp2040/include (the" -> "beyond src/hal/usbhid (the"
  src/hal/rpi4/am_disk_menu.h:61      "firmware/rp2040/src/am_keymap.c, ..." -> "src/hal/usbhid/am_keymap.c, ..."
  No other line of the 24 files changes (P-3 (a)); no other mention of the old paths remains in them.
Modified (5):
  firmware/rp2040/CMakeLists.txt (spec 2.1): set(AMINDS_USBHID ${CMAKE_SOURCE_DIR}/../../src/hal/usbhid) before add_executable;
    the ten units as ${AMINDS_USBHID}/am_<unit>.c in the same order with the same trailing comments (re-aligned); the include
    directories include, ${AMINDS_USBHID}, ${CMAKE_SOURCE_DIR}/../../include in that order; the header comment as spec 2.1 (4).
  CMakeLists.txt (spec 2.2, 2.5): the six unit-test targets' 28 path lines (target names, add_test names and verify lists
    unchanged; :3038's comment kept); verify runs check_usbhid_move.sh and its --selftest after check_rpi4_driver_syntax.sh
    (now :4808-4811).
  tools/check_rpi4_driver_syntax.sh (spec 2.4): FW's -I src/hal/usbhid; the eight echo/compile pairs repointed; D4 a: am_hostmap.c
    and am_pad_quirk.c added after am_pad_report.c's pair. All ten compile freestanding with the host cc (Debian 14.2.0-19).
  tests/check_audio_lazy_structure.sh (spec 2.6): want_d gains
    "src/hal/usbhid/am_keymap.c am_keymap_build 1 O" and "src/hal/usbhid/am_keymap.c am_keymap_validate 1 Z" after
    src/hal/rpi4/freestanding.c's row (57 -> 59 rows); the expect text "59 rows since R0566 (...)" without backticks (C2-1); the
    bracketed note above got_d=.
  src/hal/rpi4/am_disk_menu.h: the comment line above.
Added (3), under releases/R0566_USB_Sources_And_Move/:
  tests/host/check_usbhid_move.sh   the standing check, M1-M7 (+ P0), --selftest with 13 mutants (spec 3)
  tests/host/build_identity_r0566.sh  the identity proof P-1..P-3 (spec 4)
  docs/gate3/directory_sweeps.md   the directory-sweep step (spec 5)
Not changed: src/hal/rpi4/CMakeLists.txt, src/machine/, include/, reference/, tools/refexport/, tools/oracle/, any frozen
release's file (test_pad_quirk.c, test_dm_firmware.c, the R0564 build scripts), any unit's code.

The project's CPU-milestone documentation conventions, stated for this release: no instruction is added, so there is no
MASK/MATCH derivation, no CCR formula, no fallible-operation count, no A7 aliasing and no PC advancement to state - R0566 touches no
CPU, machine or chipset state, and no compiled byte of any machine or Pi image (P-1). Test and check counts: section 4.

-----------------------------------------------------------------------------------------------------------------------------
3. Order followed (spec 5), and the directory-sweep step
-----------------------------------------------------------------------------------------------------------------------------
AT-1 first (4e700201: the ratification was his at f680daee; the drafts unchanged since 463b4ec4; the texts placed with their
RATIFIED status before any code). Then the sweep step in this work tree with the renames and edits staged (git status 24 R, 5 M,
1 A at the time), then the code commit, then AT-4, AT-6, AT-5 (in the identity run), AT-7/AT-8 (the verify), AT-2, AT-3.
(The identity run, which carries AT-2..AT-6, ran before the verify only because R0565's verify held the host's verify slot; the
host-sharing rule, one verify at a time.)

The sweep step (docs/gate3/directory_sweeps.md): the verify target's commands were parsed, 154 scripts searched (107 named by
verify, 47 named by those), every hit read; 31 existing checks sweep the work tree's src/, tests/ or firmware/ by directory
(section A, with R0566's own check beside them), 16 more sweep something else (reference/, a fixed commit, their own scratch or
build directories) and were run anyway (section B). ALL PASS on the moved tree with the same [PASS] counts as at B; the
only difference is the src/ sweeps' file count (107 -> 127). No check beyond spec 2.6's row needed an amendment; spec 2.8's file set
is unchanged. The build-backed ones were run on the moved tree: mutate_cores 26/26 killed, mutate_fw_hold 9/9, mutate_observation_7c
8/8, mutate_bf 9/9, mutate_observation_7d 20/20, check_smp_flip F8 (copies firmware/ and builds) PASS.

-----------------------------------------------------------------------------------------------------------------------------
4. Acceptance evidence (spec 5; Gate 4 reads it)
-----------------------------------------------------------------------------------------------------------------------------
 AT-1  PASS  ratification before the code commit: risposte.md (f680daee) and the ADR status lines (4e700201), the code at 0e772274.
             (Spec 5 names "gate2_review.txt" as AT-1's record; the Gate 2 records are docs/gate2/blind_review_1.md and
             blind_review_2.md.)
 AT-2  PASS  P-1: F, H and bootstrap kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R (hashes below); F's three
             configure witnesses at B and R; H board-hash=on with build identity unknown-dirty at both; R's Pi dependency union
             (99 paths) names nothing under firmware/, src/hal/usbhid/ or tests/hal/; git diff B R meets it in exactly
             {src/hal/rpi4/am_disk_menu.h}.
 AT-3  PASS  P-2: aminds_kbd.uf2 and .bin cmp-identical; precondition git diff df26962e B -- firmware include/aminds/am_packet.h empty;
             the .uf2 at B and R has sha256 d9753901... and is cmp-identical to his RP2040's file (read only); the ELF's allocated
             sections (name, address, size) equal; the diagnostic -DAMINDS_TUSB_LOG=ON build configures and builds at R.
 AT-4  PASS  P-3 (a), (b): 24 renames, 23 at R100, the 24th R098 am_hid_report.h whose diff is exactly spec 1.2's line; the renames are
             exactly spec 1.1's; the other files are exactly spec 2.8's five plus releases/R0566_USB_Sources_And_Move/ files;
             am_disk_menu.h's diff exactly spec 1.3's line.
 AT-5  PASS  P-3 (c): the six targets exit 0 at B and R with identical standard output: test_rp2040_firmware 115 lines, 90 [PASS]
             (+ "ALL TESTS PASSED": the 91 of R0564's Gate 3); test_pad_quirk 9 PASS; test_am_keymap "All keymap tests passed.";
             test_am_hid_report 28 [PASS]; test_am_hid_mount 26 [PASS]; test_dm_firmware "[PASS] T-FW".
 AT-6  PASS  P-3 (e): FAIL at B (M1 M2 M4 M7), P0 and M1-M7 PASS at R, --selftest 13/13 mutants killed each by its own row
             (docs/gate3/check_usbhid_move_out.txt).
 AT-7  PASS  all ten units (eight before, and by his D4 a am_hostmap.c and am_pad_quirk.c) compile freestanding from src/hal/usbhid/
             inside verify, then "[PASS] the input driver and RP2040 firmware logic compile freestanding" (verify log 45868-45878).
 AT-8  PASS  the full verify on a clean clone of R (0e772274), run alone under the timing lock: VERIFY_EXIT=0, no line beginning
             [FAIL], 33933 lines containing [PASS], 2 [SKIP] by design; R0536 T10/T11 passed at the first run (18:13:06-19:47:05).
             B's count, measured the same way (B is not a freeze commit): 33910 on a clean clone of 4e700201, VERIFY_EXIT=0, after
             one R0536 T10 flake at B (attempt 1, dead=0x3), re-run alone (PASS), then verify once more (PASS). 33933 = 33910 + 23,
             the 23 lines of spec 2.5's four commands; the [PASS] lines otherwise equal but for row (d)'s text and R0562's four
             pointer-bearing FNV values (ASLR)
             (docs/gate3/verify_record.md).
 AT-9  none: zero sittings. Every Pi image R0566 could ship is cmp-identical to the image built without it, F's to the shipped
             image on his card; the RP2040 image is cmp-identical to the file already on his RP2040: nothing to boot, nothing to
             flash (spec 6). Bare-Metal Target Validation is not needed by this release, and none was attempted.

Hashes (sha256), equal at B and R (docs/gate3/identity_record.md):
  F    kernel8.img 93774960694a920bf92d698a6e2be00469f880597e66bbc9dcbefa050e38a831 (= kernel8-r0563-shipped.img on his card)
       aminds_rpi4_boot.elf 3ea1f023e8a80e04ea01cf54a95512a847eea3fdd09f1691e5377181e039cfff
  H    kernel8.img d367d7be248255850c52b462777e96f0e33e17b7b4e8d6bd5ce582f068295f81
       aminds_rpi4_boot.elf f637aba9aa6d7aa5d4ffed5b700b93c27975f6888e58eb32f05d6ee6829e9f18
  boot kernel8.img 71b42665580ff0b9316f83f55b3d6123bfde6a34e03830ea82e23fad66838294
       aminds_rpi4_boot.elf 1c0d047f1cfba0ba677129507b1c23f7448fde46d9332d57b49a2dfe31fd7203
  RP2040 aminds_kbd.uf2 d9753901b13fede4865413d4d14fc3426947167b326f2834d4f245cf0adf1e89 (= aminds_kbd-r0564.uf2 on his RP2040)
         aminds_kbd.bin 0b4c0af4f6ba18ce94f92f7a0936f5c14530319a442b8892895442ada2b3168b

Not run, and why (spec 4.4): the host Oracle (R0566 touches none of src/machine/, reference/, tools/refexport/, tools/oracle/, and
every Pi image is cmp-identical); no board sitting.

-----------------------------------------------------------------------------------------------------------------------------
5. Deviations from the spec text (none changes a decision of his)
-----------------------------------------------------------------------------------------------------------------------------
 D-1  Spec 2.5's second echo, "Checking R0566 - check_usbhid_move.sh's mutants each fail it...", carries ONE apostrophe. CMake's
      Makefile generator escapes an echo argument's spaces but leaves quotes raw, so the generated recipe line is an unterminated
      shell quote: run alone it gave "sh: 1: Syntax error: Unterminated quoted string" (exit 2), and verify would have stopped
      there. (The existing echo lines with apostrophes work only because theirs come in pairs.) Worded instead "Checking R0566 -
      the mutants of check_usbhid_move.sh each fail it...". Found before the commit by running the four new recipe lines; the same
      family as Gate 2 attempt 2's C2-1. The spec text is not edited here (a ratified text); the coordinator may annotate it.
 D-2  check_usbhid_move.sh carries a row P0 beyond spec 3's M1-M7: the include parser and the two CMake readers run on known
      lines first. Reason, found in Gate 3's own first draft: an awk program that used `close` (an awk builtin) as a variable
      errored, printed nothing, and M3, M5 and M6 PASSED on empty output. P0 makes that failure fail the run. The mutants are spec
      3's thirteen, unchanged.
 D-3  Ordering: the ratified texts (the brief's step 9) were committed first (4e700201), as AT-1's record, before the sweep and the
      code commit. B is that commit, docs only, so P-3 (b)'s file set is the code commit's alone.
 D-4  firmware/rp2040/CMakeLists.txt: the ${AMINDS_USBHID} include entry has a trailing comment, and the ten source lines' trailing
      comments are re-aligned to one column. Comments only; M4 strips them; P-2 shows the image unchanged.
 D-5  Not done, left to the coordinating session: the dated inline notes of ADR-0034 A2.8 rows 1-11 (ADR-0034's own clauses, the
      packet contract's ARG row, ADR-0086 D1.1, Annex A.4) and ADR-0088 Amends rows 1-2 (ADR-0060 S4, ADR-0073 S5). Spec 2.8 places
      them "at ratification, separately"; the brief's step 9 named only the two ADR texts. Nor are the Release Document, the
      milestone state file or SIMD Paths' file updated: the orchestrating session carries this record into them.

-----------------------------------------------------------------------------------------------------------------------------
6. Test-authoring bugs found and fixed (recorded, as the project records them)
-----------------------------------------------------------------------------------------------------------------------------
 T-1  check_usbhid_move.sh, first draft: `close` used as an awk variable; M3, M5, M6 passed vacuously. Fixed (od/cd), and P0 added
      (D-2). Found by reading the first run's stderr, before any commit.
 T-2  check_usbhid_move.sh, P0's first draft: its foreign-include line bypassed the filter it was meant to test, so P0 failed on a
      correct parser. Fixed by splitting foreign_filter out of foreign_includes. Before any commit.
 T-3  build_identity_r0566.sh, attempt 1 (after the code commit): three [FAIL] lines that were the script's own - P-1 (c)'s
      arbitrary "more than 100 paths" floor against a real 99-path union; P-3 (a)'s `| sort` bound to the second loop only; P-3
      (e)'s pattern *" M1 "*" M2 "* consuming the one space between M1 and M2. Every image was already cmp-identical in attempt 1.
      Fixed in 5f063bbd and the proof re-run whole: PASS. Attempt 1's log is kept outside the repository
      (/home/francesco/aminds-build/r0566-identity-out/identity_run_attempt1.log); docs/gate3/identity_record.md names it.
 T-4  My first sweep-runner wrapped `cd ... && bash ...` in `nice`, which cannot run the builtin cd (exit 127 on every line);
      fixed before any result was read. (A tool outside the repository; no record changed.)

-----------------------------------------------------------------------------------------------------------------------------
7. For Gate 4 (Opus, rule 13) and beyond
-----------------------------------------------------------------------------------------------------------------------------
 - The overlap with R0561 (spec 2.7) stands: if R0561 integrates second, its rebase owes the two am_keymap.c rows in both
   check_audio_lazy_structure.sh and its own check_cia_lazy_structure.sh; if R0566 integrates second, its own rebase owes them in
   check_cia_lazy_structure.sh. R0565 touches neither file.
 - If main moves before R0566's freeze, the identity proof is differential by design: re-run build_identity_r0566.sh with
   the new B (main merged in) and R (the code commit on it). Observed: R0565's freeze verify ran on this host during Gate 3
   (/home/francesco/aminds-build/r0565-freeze-verify; it ended VERIFY_EXIT=2 at 20:25, the other session's to read), so R0565 may
   freeze into main first. Its recipe would then name B's F image (spec 4.1: "R0565's recipe if R0565 has frozen into B"); the
   script refuses to guess and stops if B carries a later shipped recipe.
 - check_usbhid_move.sh's life after P1 (spec 3): M2's set is amended when a unit is added; M6 is amended by name at P4; M1 and M4
   retire with the RP2040 path.
 - Scratch used and removed: /home/francesco/aminds-build/tmp/r0566-identity (removed); outside the repository and kept for
   Gate 4: /home/francesco/aminds-build/r0566-identity-out, /home/francesco/aminds-build/r0566-sweeplogs,
   /home/francesco/aminds-build/r0566-sweep (a host build tree), /home/francesco/aminds-build/r0566-verify (the verify clone).
