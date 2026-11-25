R0571 - GATE 4: THE ACCEPTANCE RECORD, 2026-11-25
=================================================

Model in force: Sonnet 5.5 (claude-sonnet-5-5), a subagent of the coordinating session, as the Release Document's Gates table says.
Nothing on the board; P2 has no sitting. Gate 4 does not freeze, merge or deliver anything. No ROM or ADF byte is in this record.
Worktree /home/francesco/aminds-build/r0571-gate0-wt, branch r0571-gate0, head 2f553d61 at the start of this Gate.

THE CODE'S IDENTITY WITH THE EVIDENCE
  The full verify ran on a clean clone of 110dedeb (gate3_record.md:209-211; VERIFY_EXIT=0, 34,941 [PASS], 0 [FAIL], 2 [SKIP] by design).
  Checked for this record, at HEAD:
    git diff --stat 110dedeb..HEAD -- src include tools tests CMakeLists.txt reference firmware third_party 'releases/*/tests'
  printed NOTHING (exit 0). git diff --stat 110dedeb..HEAD lists 17 files, all documents: EXTERNAL_DRIVES_MILESTONE_STATE.md, the
  ADR (docs/adr/0092-external-drives-board.md, a rename .txt -> .md, 0 lines), the Release Document, docs/gate2/risposte.md (+4 lines), the
  Gate 3 records (renames .txt -> .md; two of them, the mutants records, +/-2 lines), docs/gate3/verify_record.md (+37) and
  docs/gate3_record.md (+39/-). The verify therefore stands for the tree at HEAD.
  Likewise 6dd584f1 (the identity's R) .. 110dedeb: git diff --stat over src include tools CMakeLists.txt tests printed nothing; the
  only differences are in R0571's own tests/host (the runner mutate_r0571.sh, xd_off_view.py) and records.

WHAT WAS RE-RUN HERE (docs/gate4/rerun_record.md; flock -x .timing.lock, nice -n 19, TMPDIR=/home/francesco/aminds-build/tmp; build trees
/home/francesco/aminds-build/r0571-g4-* , removed at the end by literal path)
  a. F, built from a git archive of HEAD 2f553d61 with R0569's recipe's configure line (name r0569-f, Wb13_1.adf, the Kickstart ROM read
     in place), SOURCE_DATE_EPOCH=1795003200: build rc=0; sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a;
     `cmp` against /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img (read only): IDENTICAL.
     (The identity record's own F is at 6dd584f1; this is the same sha at HEAD, the independent confirmation of AC-1's I1 row.)
  b. The host tests by ctest on a host build of HEAD (test_xd_config, test_xd_storage, test_xd_driver built, nothing else):
     r0571_config PASS, r0571_storage PASS, r0571_driver PASS, r0571_boot (check_xd_boot.sh) PASS, r0571_off_view PASS; 5 of 5.
  NOT re-run (needs the ROM, the ADFs, a ~1.5 h verify, or the oracle build; cited from Gate 3 only): T-LIFE, T-HASH, T-RX,
  board_compare.sh --selftest (tried: it needs the oracle build, "REFUSED: no oracle"), T-BSS/H1, the mutants, the verify, the identity's
  B side and its host-object rows.

-----------------------------------------------------------------------------------------------------------------------------
1. The acceptance items (Release Document, Acceptance 1-11)
-----------------------------------------------------------------------------------------------------------------------------
AC-1  Identity (13.1). PASS. docs/gate3/identity_record.md (28 rows PASS: F, H and boot kernel8.img and ELF cmp-identical at B f7e2a83e
      and R 6dd584f1; F sha256 daf1645b... = the shipped image's; the 12 machine objects identical raw; refexport and refexport_new
      identical after objcopy --strip-debug -R .note.gnu.build-id; check_rpi4_boot_image.sh's output on F identical, 57 lines, 41 PASS);
      gate3_record.md:198-205. Independently confirmed here for F at HEAD (re-run a): cmp-identical to the shipped image.
AC-2  The configuration (13.2). PASS. gate3_record.md:42-44: test_xd_config 257 checks, 0 failures (every form and refusal of 2.4, the
      4,096 boundary, a500_pal on refusal, pure function). Re-run b: r0571_config PASS.
AC-3  The boot order (13.3). PASS. gate3_record.md:44-48: check_xd_boot.sh 16 rows PASS in the XD and default views (fails ten rows on B:
      docs/gate3/tests_on_base.md); T-LIFE (xd_life_r0571, docs/gate3/life_record.md) five lifetimes, every one of 62,495 barriers equal
      to a fresh composition's; mutants X5, X6, X21, X31 kill it. Re-run b: r0571_boot PASS. Not re-run: T-LIFE. The PC cannot run the
      EMMC2: the board half of K1 is read at P3's first boot (Release Document, Risks K1), not claimed here.
AC-4  Storage records and identity on real FAT images (13.4). PASS. gate3_record.md:48-49 (test_xd_storage, 51 checks, 0 failures, four
      FAT32 images built by script, synthetic payloads). Re-run b: r0571_storage PASS. Finding H1 (below) belongs to this row: it is a
      refusal that is safe, not a failure.
AC-5  The power-on diskettes and their refusals, from the board's own text (13.5). PASS. gate3_record.md:49-52 (test_xd_driver, the text
      extracted by extract_xd_driver.sh; DF1 present/absent/load-fail/insert-refused/in DF0/in DF1; C-3 a; DF0's lines equal the default
      view's); docs/gate3/driver_record.md. K-DF1ONLY recorded, not asserted (:52-57; see H2). Re-run b: r0571_driver PASS.
AC-6  The swap (13.6). PASS. gate3_record.md:58-62 (one countdown; the gesture's refusal with `current` restored, ks_disk_swap not called;
      a per-drive swap with eject, insert at +100, /KBRST inside; DF0's word untouched); X12-X14, X22-X26 kill it.
      Re-run b: r0571_driver PASS.
AC-7  W1 a (13.7). PASS. gate3_record.md:63-64: two drives committed in one field both on the card in that field, DF0's first; a DF1
      write failure retried on DF1's own cadence; X15, X16 kill it. test_xd_driver 88 checks in all. Re-run b: PASS.
AC-8  The hash record replayed on the host (13.8, 13.9). PASS (cited, not re-run). gate3_record.md:65-70, docs/gate3/hash_record.md,
      rx_record.md: T-HASH PASS over 131 fields with the DF1 ADF, REFUSED on another ADF, on the ADF omitted, on an inconsistent [XD]
      line; the profile named wrongly FAILs at field 0 (F-HASH-PROF, M14: "not PASS" is what is asserted); board_compare.sh --selftest 30
      of 30; T-RX X1-X5; non-XD captures read as today (the 20 R0542 cases unchanged). One reading to carry: M13 (F-RX): the exporter's
      script cannot express "before the first step", so T-RX asserts frame/audio equality with the field-0 script and the first barrier
      holding DF1; the equality with the board's order is T-HASH's PASS.
AC-9  The XD board build and the H1 record (13.10). PASS (cited, not re-run). gate3_record.md:170-179, docs/gate3/bss_record.md: after the
      defect of the first run (the XD board-hash image did not compile, ks_xd_tag; fixed at 18d34f01) the XD F image has .bss 18,371,264 B
      inside the restated bound [5,099,392, 20,196,932), the no-cores XD image 1,524,704, the board-hash XD image compiles, the menu-on
      refusal prints what to type, the base's script FAILS on the XD F (the bound is what moved), _stack_top inside RAM. The hot-loop
      comparison is information only (enter_one_cck.part.0 2,803 lines default, 3,129 XD): the obligation stays P3's (R-XD-HOTLOOP).
AC-10 The mutants (13.11). PASS, with one equivalence argued. gate3_record.md:184-195, docs/gate3/mutants_record.md: 39 run, 38 KILLED
      (X1-X31 without X27b, X28b, X28c, X19b, C1-C5); X19 SURVIVED and is argued equivalent (the insert carries no time stamp and
      Kickstart's first step touches no drive; T-RX and T-HASH pass on it; X19b, the insert after 200,000 steps, is killed); X19h
      SURVIVED too (the same argument, T-HASH). Spec 13.11 allows an argued equivalence ("equivalences argued in the Gate 3 record").
      The Release Document says "X1-X22 are killed": X19 is the one inside that range that is not killed; reading: it is the argued
      equivalence 13.11 provides for, and this Gate does not judge the argument weaker than R0570's M7 precedent. Flagged for the
      coordinating session to carry into Gate 5's wording (not a failure). X27b does not apply (C-3 b not chosen).
AC-11 The full verify (13.12). PASS. gate3_record.md:209-211, docs/gate3/verify_record.md: 110dedeb, VERIFY_EXIT=0, 34,941 [PASS], 0 [FAIL],
      2 [SKIP] (S1, B14) by design; +33 against R0570's 34,908 (block 19 and the amended checks). The tree at HEAD differs from 110dedeb
      in documents only (above). Gate 5's verify on main after the merge is the one that counts at the freeze (R0570's practice).
Items without a sitting: none owed; P2 has none (Release Document: "There is no sitting").
Verdict: 11 of 11 rows PASS; none FAIL; none NOT DEMONSTRATED. Rows 3, 8 and 9 stand on Gate 3's run records for the parts not re-run here.

-----------------------------------------------------------------------------------------------------------------------------
2. The two items owed before the freeze
-----------------------------------------------------------------------------------------------------------------------------
(a) R-XD-FATFS: the FatFs known-problems page re-read, 2026-11-25 14:53 UTC (docs/gate4/fatfs_patches_2026-11-25.txt, text of the
    page; sha256 of the HTML 5473a9b11b4d66a80eb35401d585cf055c8e5ced7e3447d0e93f233ab9d14d96).
    Found: https://elm-chan.org/fsw/ff/ (home) links "Changes" (updates.html) and "Latest Patch" (patches.html = "FatFs - Known Problems and
    Patches"). The page lists three entries: 3. July 10, 2026 (seven CVEs, CVE-2026-6682/6687/6688/6685/6683/6686/6684; "apply patch-2 to ff.c
    with patch-1" for the three marked (*)); 2. September 13, 2025 (patch-1, minimum volume size 64 sectors, f_mkfs); 1. August 3, 2025 (the
    Unicode conversion tables, ffunicode.c). NO ENTRY IS DATED AFTER 2026-07-10. The HTTP header says last-modified 2026-07-25, after the
    newest entry's date; the page text has nothing dated after 2026-07-10, so the later modification is not read as an entry (stated, not
    resolved: unsourced what changed). updates.html's newest revision is R0.16 (Jul 22, 2025); no R0.16a or R0.17.
    Against the functions used here (f_open, f_read, f_write, f_lseek, f_close, f_mount, f_opendir, f_readdir): the July 10 entries are
    BPB size (CVE-2026-6682, FAT size field of a broken BPB: touches f_mount on a corrupt card, fixed by patch-2, which the pin carries:
    docs/adr/0060 S2 "R0.16 with patch 2"), exFAT label and cluster count (6687, 6683: exFAT, not enabled by the pin per ADR-0060),
    the LFN buffer length (6688: f_readdir/f_opendir's name buffer, the caller's sizing; ADR-0060's register already holds it, no new
    f_readdir site in this release), and 6685/6686/6684 described by the author as harmless, documented, or not covering R0.16. No entry
    is new and none touches the one new f_read site (the configuration's read, at most 4,096 bytes, ADR-0092 D2). R-XD-FATFS: re-read done;
    nothing to act on; it can be closed at the freeze.
(b) ctest r0571_off_view. What the spec says: specs/external_drives_board.txt 1.1 states the rule ("every src/hal/ line added or changed is
    inside #ifdef AM_EXT_DRIVES, with #else keeping today's text"); the spec has NO sentence on the check's retirement (grep for
    retire/freeze/off_view/hunk: nothing relevant; the only 'freeze' hits are line 202/289 on the verify and line 300-301 on registers).
    The retirement is stated in gate3_record.md:75-77 ("to be retired at the freeze") and :219-220. Precedent: R0570's
    check_xd_hunks.sh, retired at its freeze (R0570 gate5_freeze.md; the comment kept at CMakeLists.txt:4310 on main: "r0570_hunks
    (check_xd_hunks.sh) RETIRED at R0570's freeze, 2026-11-24 (spec 12.10): it guards the release's diff, not the tree"). The reason is the
    same: the test compares each edited file's AM_EXT_DRIVES OFF view with the file's text at f7e2a83e (a hard-coded BASE), so after the
    merge it would compare with a past state of main, and R0568's rebase and every later release's edit would fail it. It is not in the
    verify (gate3_record.md:76), so the verify count (34,941) does not change.
    Proposed edit, for Gate 5 (not made here): in CMakeLists.txt, delete the add_test(NAME r0571_off_view ...) statement (4349-4351
    at HEAD, three lines ending "... tools/refexport/refexport_main.c WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})") and put in its place the
    comment line, in R0570's form:
      # r0571_off_view (xd_off_view.py --check f7e2a83e ...) RETIRED at R0571's freeze (gate3_record.md section 2): it guards the release's diff against B, not the tree.
    Keep tests/host/xd_off_view.py itself: the mutation runner's C5 and OFFV row call the script directly (mutate_r0571.sh:52, :94), not
    the ctest, so the retirement leaves the mutants intact (C5 stays killable by hand; run by name). The spec should gain one sentence in
    Gate 5's documents (spec 1.1 or 13.12) saying so, as R0570's spec 12.10 did.

-----------------------------------------------------------------------------------------------------------------------------
3. Findings that are his to decide (gate3_record.md section 4, "HIS TO DECIDE": none blocks the freeze)
-----------------------------------------------------------------------------------------------------------------------------
H1  The DF0 whole-image write-backs refused after a DF1-DF3 load (F-WB, T-STOR S5; gate3_record.md:143-146).
    The record: the write-backs (am_storage_writeback / _span) are record 0's (ADR-0092 D4.2) but the path they open is single and set by each
    call (D4.1), and they take no name; so after a load into DF1-DF3's record, record 0's write-back opens the LAST-LOADED file, guard 1
    refuses it, and NOTHING is written to either file. They are unreached from the Kickstart image (main.c :2745-2756, per the record) and
    host-tested only. If he wants them usable after a DF1 load, record 0 would keep its own path (one more field than D4.1's list);
    otherwise the refusal stands, "safe" (the record's word). Not asserted by me beyond the record: I re-ran r0571_storage (PASS) but did
    not re-read S5's code. The AHRM/RKRM say nothing on it (it is a model-side storage matter, not hardware).
H2  Kickstart 1.3 with DF0 empty identifies DF1 at field 104 and never reads it again (K-DF1ONLY, C-3 a's cost; gate3_record.md:52-57,
    :147-148; docs/gate3/df1only_record.md).
    The record: a500_pal_df1, DF0 empty, the Workbench 1.3 diskette in DF1, 6,000 fields: DF1 identified at field 104 (34 select falls, all
    in that burst), steps while selected 0, track reads with DF1 alone selected 0, motor on 1; its CHNG* never cleared (df1only_record.md
    prints "CHNG* cleared at field -1": -1 is the program's sentinel for "never", xd_life_r0571.c:197); the frame hash last changed at field
    207 and is stable over the remaining 5,793 fields; free memory 975,656 bytes constant from field 1,000 to 6,000. The record's
    conclusion: "on this model, Kickstart 1.3 does not boot from DF1 with DF0 empty and does not read it", tagged [MODEL]; the cost of C-3 a
    is a DF1 diskette sitting unused until DF0 gets one; C-3 a stands as he chose it. The observation "never selected again" is the
    model's behaviour of the project's Kickstart 1.3 ROM, not a sourced fact about the real machine.
    What the AHRM/RKRM say: nothing found. Gate 0's sweep of the AHRM corpus (/home/francesco/ahrm_adcd21/txt, 745 nodes; docs/gate0_research.md
    section 13.1, :499-511) found no node on a boot drive ("none names a boot drive"; 'df1': none) and says Kickstart's behaviour with DF1
    loaded and DF0 empty "is not sourced [UNSRC]". Checked again here with one grep of the same corpus for 'boot' within 60 characters of
    'df0'/'drive 0'/'internal drive'/'first drive' (either order): no file; and 'df1': no node. RKRM: NOT CHECKED (no RKRM extract found in docs/;
    the corpus is the AHRM's). So "Kickstart 1.3 boots only from DF0" is NEITHER confirmed NOR refuted by a source here; do not assert it
    from memory.

-----------------------------------------------------------------------------------------------------------------------------
4. State at the end of Gate 4
-----------------------------------------------------------------------------------------------------------------------------
Gate 4 DONE on the host, 2026-11-25: 11 of 11 acceptance rows PASS (three standing on Gate 3's records for what was not re-run); F at
HEAD cmp-identical to kernel8-r0569-shipped.img; the five ctests PASS; R-XD-FATFS re-read, no entry after 2026-07-10, nothing to act on;
r0571_off_view's retirement proposed (the edit is Gate 5's); H1 and H2 are his, neither blocks. The shipped image stays
kernel8-r0569-shipped.img; nothing delivered. Next: Gate 5 (Sonnet), the freeze, merged to main under rule 4 (R0571 first, R0568 rebases,
ADR-0092 D13.3 inverted). Records to convert from .txt: this file and docs/gate4/*.txt (update_script.py.txt kept as a script record).
