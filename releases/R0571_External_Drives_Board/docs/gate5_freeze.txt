R0571, Gate 5: the freeze, 2026-11-25
=====================================

The session ran Gate 5 on Sonnet 5.5 (claude-sonnet-5-5), a subagent of the coordinating session; the project's .claude/settings.json
carries no model key. Gate 3 ran on Opus (rule 13), Gate 4 on Sonnet. Written as .txt (the session cannot write .md files); the
coordinating session may convert it, as it did R0570's.

1. His words, verbatim
  - Gate 0, 2026-11-24: B1 "a: un file /aminds/drives.txt (Recommended)", B2 "b: sì, per DF1-DF3 (Recommended)", S1 "a: uno alla volta
    (Recommended)", S2, W1, H1 "a: sì, tutte e tre (Recommended)" (docs/gate0/risposte.md).
  - Gate 2, 2026-11-24: ADR-0092 and the specification revision 2.1 "a: ratifico (Recommended)"; W1 "a: tutti entro il campo
    (Recommended)", C-3 "a: si caricano comunque (Recommended)", X1 "a: niente menu fino a P3 (Recommended)" (docs/gate2/risposte.md).
  - The freeze, 2026-11-25, to the question "Congelo e unisco?" (docs/gate5/risposte.md): "a: congela e unisci (Recommended)". The option
    said: R0571 enters main; the delivered image stays kernel8-r0569-shipped.img; no boot; P3's (R0572) Gate 3 can start when R0568 is
    also in main.
  - Gate 5's H1 (the DF0 whole-image write-backs refused after a DF1-DF3 load, F-WB): "a: sì, il rifiuto resta (Recommended)". No code
    change; no register row opened (the refusal stands as built; the write-backs are unreached from the board). H2 (K-DF1ONLY: with
    DF0 empty Kickstart 1.3 on the model identifies DF1 at field 104 and never reads it again; the real Kickstart's rule not found in the
    AHRM, the RKRM unchecked) was given as information, no decision asked.

2. The identity
  - Code: b496aa5c, with the hash-image fix 18d34f01 and the pre-scan amendments 6dd584f1; everything after 110dedeb is documents
    (Gate 4: git diff --stat 110dedeb..HEAD over src include tools tests CMakeLists.txt reference firmware third_party releases/*/tests
    printed nothing). The freeze commit adds exactly one build-file change, section 4.
  - All of the machine and board change is behind AM_EXT_DRIVES (build option AMINDS_EXT_DRIVES), OFF. The default images are identical to
    B (f7e2a83e) (docs/gate3/identity_record.md, 28 rows PASS: F, H and boot kernel8.img and ELFs cmp-identical; the twelve machine
    objects identical; refexport and refexport_new identical after objcopy --strip-debug -R .note.gnu.build-id; check_rpi4_boot_image on F
    identical, 41 PASS).
  - THE SHIPPED IMAGE DOES NOT CHANGE: kernel8-r0569-shipped.img (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a),
    because the option is off. kernel8-r0565-shipped.img stays the rollback. Nothing is delivered; the delivery directory is not touched.
  - No Reference correction (no file under reference/ differs from B). No tag. check_cck_structure.sh's base not moved. No Manifest change.
  - ADR-0092 RATIFIED 2026-11-24 (docs/adr/0092-external-drives-board.md) with ADR-0059 A4, ADR-0070 A2, ADR-0071 A1, ADR-0084 D3.5 and
    the annotations of ADR-0068 A2, ADR-0091, ADR-0020 D1, ADR-0086.

3. Acceptance (docs/gate4_record.md)
  - 11 of 11 rows PASS (rows 3, 8, 9 on Gate 3's run records for what was not re-run). Zero sittings: host only. The ROM and the ADFs were
    read in place; no ROM or ADF byte, no ADF-derived pixel in any committed file.
  - Mutants: 39 run (X1-X31 without X27b, plus X28b, X28c, X19b, C1-C5), 38 KILLED, X19 SURVIVED and is argued equivalent (spec 13.11
    allows it; X19h, X19b: docs/gate3_record.md). The Release Document said "X1-X22 are killed"; corrected in place at this freeze with a
    dated note (X19 is the one in that range not killed).

4. ctest r0571_off_view RETIRED
  - It compared the release's diff with B (f7e2a83e) and has no meaning once the release is merged. Done in CMakeLists.txt at this freeze
    commit: the add_test(r0571_off_view) is replaced by one comment line, as R0570's r0570_hunks was; xd_off_view.py stays on disk (the
    mutation runner mutate_r0571.sh uses it). Spec 1.1 carries a dated sentence saying so (as R0570's spec 12.10 did). It was not in the
    verify target's list, so the verify's count (34,941 at Gate 3) does not change by it.

5. The register (EXTERNAL_DRIVES_MILESTONE_STATE.md)
  - Closed here: R-XD-FATFS (the FatFs known-problems page re-read 2026-11-25 14:53 UTC, no entry after 2026-07-10, none touches the one
    new f_read site: docs/gate4/fatfs_patches_2026-11-25.txt). R-XD-STORREC had closed at Gate 3.
  - Stand as opened, owner P3 unless said: R-XD-BSS (bound restated here; rule L P3's), R-XD-SAMEFILE (Francesco's), R-XD-CFGOFF,
    R-XD-BOOTTIME, R-XD-NOREQ, R-XD-MENUXD, R-XD-USBXD, R-XD-HOTLOOP (H1 of Gate 0 recorded the XD board build's hot loop as information
    only), R-XD-PERSIST, R-XD-PROFILE, R-XD-TWOSEL, R-XD-PBON, R-XD-LIGHT, R-XD-BLINK, R-XD-525, R-XD-HOTPLUG.
  - Not discharged here, and said so: nothing on the board; the board cost of the XD image, rule L with the option on, and K-DF1ONLY's
    consequence for a real drive are P3's.

6. Merge, order, delivery
  - No tag. Branch r0571-gate0 into main with --no-ff, citing his words. R0571 enters main BEFORE R0568 (ADR-0092 D13.3 inverted): R0568
    rebases onto main at its own merge (the shared lines of tests/check_flip_mbox.sh and ADR-0084 D3.5). main had moved by process
    documents only (CLAUDE.md item 1 as a table, docs/history/, docs/process_improvements_2026-11-25.md); origin/main merged into the
    branch first.
  - No delivery: the shipped image is unchanged.
  - Next: P3 (R0572, RATIFIED), whose Gate 3 waits for R0568's merge.

7. After the merge
  - The merge commit e2afece5 (main ef8f1ae9, which had not moved, plus r0571-gate0 at bddc263c, which holds the freeze commit and origin/main
    merged in; --no-ff). Pushed: main and r0571-gate0. CLAUDE.md item 1's two rows updated at 23d2d424 (a table, no dated note).
  - The full verify on a clean clone of e2afece5 (/home/francesco/aminds-build/r0571-g5-verify, cloned from /home/francesco/projects/Aminds,
    git status empty), `cmake -B build-verify`, `TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 cmake --build build-verify -j3 --target
    verify` under flock -x /home/francesco/aminds-build/.timing.lock, alone: START 16:05:55, END 17:42:42. VERIFY_EXIT=0, 34,941 [PASS],
    0 [FAIL], 2 [SKIP] (by design, as at Gate 3): the same count as Gate 3's, as predicted (r0571_off_view was never in the verify list). No
    rerun needed. Log /home/francesco/aminds-build/r0571-freeze-verify1.log (51,029 lines, sha256
    98653a2426727f9cbbd912b85dfec371e66ab8108f227c51f2be377577b75a41). The clone was removed afterwards.
  - The shipped image rebuilt from e2afece5 by releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh (git archive outside every
    work tree; log /home/francesco/aminds-build/r0571-ship-merge.log): "R0569 SHIPPED: ALL CHECKS PASS": kernel8.img
    daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a built twice cmp-identical, ELF a84c6bf7...; CONTROL b01d846d... = the
    stacked F; shipped vs control one byte. `cmp` of shipped-1/kernel8.img against
    /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img: IDENTICAL (exit 0). The delivery directory was not touched.

8. Deviations
  1. This record is .txt (the session cannot write .md files).
  2. The freeze commit changes CMakeLists.txt (section 4); no image depends on it.
