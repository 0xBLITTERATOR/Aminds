R0570, Gate 5: the freeze, 2026-11-24
=====================================

The session ran Gate 5 on Opus 5.5 (claude-opus-5-5), a subagent of the coordinating session; the project's .claude/settings.json
carries no model key. The Gate Model Policy names Sonnet for Gate 5 (Release Document, Gates table): this is a recorded rule-14
deviation, the model the subagent was given. Gate 3 ran on Opus (rule 13), Gate 4 on Sonnet. Written as .txt (the session cannot write
.md files); the coordinating session may convert it, as it did R0569's.

1. His words, verbatim
  - Gate 0, 2026-11-24: G1 "a: nessuna modifica (Recommended)", M1 "b: dietro un'opzione spenta (Recommended)", M3 "a: solo PAL, quattro
    (Recommended)", M4 "a: una convenzione dichiarata (Recommended)" (docs/gate0/ and the Release Document).
  - Gate 2, 2026-11-24: ADR-0091 revision 3.1: "a: sì, ratifico (Recommended)"; D-PBON (b) confirmed: "b: confermo la convenzione
    (Recommended)" (docs/gate2/risposte.md).
  - Gate 3's findings, 2026-11-24 (docs/gate3/risposte_gate3.md): 12.9 "b: spostarlo a P3 (Recommended)"; V2 "a: approvo la correzione
    (Recommended)"; the verify's rule "a: sì, va bene (Recommended)".
  - The freeze, 2026-11-24, as received, to the question "Congelo R0570 e la unisco a main?": "a: congela e unisci (Recommended)". The
    option he chose said: R0570 becomes FROZEN and goes to main; the shipped image stays kernel8-r0569-shipped because the option is off;
    after the merge the full verify is redone on main.

2. The identity
  - Code commit c856156b, fixes to a2fecd8c (the verify's two causes, section 4); everything after a2fecd8c is documents only, checked at
    Gate 4 (git diff --stat a2fecd8c HEAD over src include tools tests CMakeLists.txt reference firmware third_party releases/*/tests:
    empty). The freeze commit adds exactly one build-file change, section 5.
  - All of the machine change is behind AM_EXT_DRIVES, build option AMINDS_EXT_DRIVES, OFF. The default images and host binaries are
    IDENTICAL to main 74e5a65c by R0566/R0567's differential method (docs/gate3/identity_record.md, 29 of 29 rows; rerun on a2fecd8c):
    F, H and boot kernel8.img and ELFs cmp-identical; the twelve host machine objects and refexport/refexport_new identical after
    objcopy --strip-debug -R .note.gnu.build-id; check_cck_structure --verify PASS, its base unmoved (836a7801 / 8d83b210).
  - THE SHIPPED IMAGE DOES NOT CHANGE: kernel8-r0569-shipped.img (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a),
    because the option is off. kernel8-r0565-shipped.img stays the rollback. Nothing is delivered; the delivery directory is not touched.
  - No Reference correction: no file under reference/ differs from main. No tag. No Manifest change (G1 a).
  - ADR-0091 RATIFIED 2026-11-24 (docs/adr/0091-external-drives-profile.md), with ADR-0020 A1, ADR-0055 A2, ADR-0061 A3, ADR-0069 A1 and
    the annotations of ADR-0022, ADR-0063, ADR-0015, ADR-0080, ADR-0068.

3. Acceptance (docs/gate4_record.md)
  - Items 1-5 and 7 MET; item 6 (spec 12.9, the hot loop) NOT R0570's, by his word (section 6).
  - Zero sittings: host only. The ROM and the ADFs were read in place; no ROM or ADF byte, no ADF-derived pixel in any committed file.

4. The full verify at Gate 3 (docs/gate3/verify_record.md)
  - Attempt 3, a clean clone of a2fecd8c, under the lock, alone: VERIFY_EXIT=0, 34,923 [PASS], 0 [FAIL], 2 [SKIP] by design (R0536's B14,
    R0534's S1). Attempts 1 and 2 stopped for two different non-timing causes, each fixed (a frozen release's check not covered by the
    sweep; this release's own echo line with an apostrophe). Read by his "a: sì, va bene (Recommended)": the third attempt's PASS stands.
  - The freeze's own verify, on main after the merge: section 9.

5. check_xd_hunks.sh RETIRED
  - The texts say it: spec 12.10 ("RETIRED at the freeze (it guards the release's diff, not the tree)"), the Release Document's item 7,
    gate3_record.md section 12 ("At the freeze: check_xd_hunks.sh retired"), gate4_record.md AC-7 ("Gate 5's step").
  - Done in CMakeLists.txt, at this freeze commit: the add_test(r0570_hunks) line is replaced by a comment, and the verify target's two
    lines (the echo "Checking R0570 the release-local hunk check ..." and `bash ${R0570_TESTS}/check_xd_hunks.sh`) are removed. The script
    stays on disk at releases/R0570_External_Drives_Profile/tests/host/check_xd_hunks.sh as the record of what it checked (H1-H3, 15
    [PASS] lines at Gate 3).
  - The verify's count therefore falls by its 15 lines: 34,923 - 15 = 34,908 expected on main after the merge. Nothing else in the verify
    list refers to it (grep of CMakeLists.txt and tests/: no other reference).
  - R0561's register row annotated, as ADR-0091's Amends table (the ADR-0022 row) and spec 5.5a.8 promise "at this release's freeze":
    SIMD_PATHS_MILESTONE_STATE.md, row R0561 (whichever of R0570 and R0561 lands second carries PB4-PB6 into the lazy CIA's version of
    am_chipset_disk_drive_pins and measures the exact-copy cost at the two new callers, or reads PB3-PB5 from the stored CIA).

6. What is NOT read, and said so
  - The board cost of the drives: nothing ran on the board. The host cost was re-measured under the lock (R-XD-NUMBERS: -O2, XD DF0
    profile +0.61 %, DF1-DF3 attached +2.31 %, the base's spread 0.04 %), the board's is unknown until P3.
  - Rule L with the option on (Spooky Town, K1/K2): not read; no XD board image exists.
  - Spec 12.9 (the object code of enter_one_cck in the XD board build against the default build's): NOT DISCHARGED, moved to P3 by his
    "b: spostarlo a P3 (Recommended)". The XD board build does not compile: src/hal/rpi4/main.c:257 pins sizeof(am_machine_t)
    (5,060,736 / 1,486,096), and ext[3] makes it 5,099,392 / 1,524,704; the edit is outside ADR-0091's scope. P3 edits main.c anyway to
    switch the drives on; it builds the XD board image (F plus -DAMINDS_EXT_DRIVES=ON), compares the object code, explains the difference
    in its Gate 3 record, and reads rule L at its sitting. Dated corrections: spec 12.9 and 8.4, ADR-0091 D3.4 and D7.3, the Release
    Document's item 6, the state file's P3 row.
  - The drives' correctness against the real hardware: validated by host tests against the AHRM, Kickstart 1.3 on the model on the four
    profiles, determinism and the Oracle on the DF0 profile (R-XD-PROFILE: the Reference cannot run DF1-DF3, §4.3 gives no criterion).
  - Caveat carried from Gate 3 (V1): the code was drafted before the test files; the tests were written from the sources before any new
    code was compiled, and 20 of 20 non-equivalent mutants are killed (M7 equivalent, declared).

7. The register (EXTERNAL_DRIVES_MILESTONE_STATE.md), as the evidence carries it
  - Opened by this release (all new at Gate 0-3): R-XD-PROFILE, R-XD-TWOSEL, R-XD-PBON, R-XD-LIGHT, R-XD-BLINK, R-XD-NUMBERS,
    R-XD-HOTLOOP, R-XD-HASHEXT, R-XD-BOOTORDER, R-XD-525, R-XD-HOTPLUG, R-XD-PERSIST.
  - Closed here: R-XD-NUMBERS (Gate 3, re-measured at c856156b: docs/gate3/kickstart_record.md); R-XD-HASHEXT (his V2 a:
    am_bus_t.ext excluded from the hash by name, the units hashed by content). R-DM-DRIVES had been closed into the milestone at its
    opening.
  - Carried, owner changed: R-XD-HOTLOOP (owner P3; closes when P3 discharges 12.9). R-XD-BOOTORDER and R-XD-PERSIST (owner P2).
  - Stand as opened: R-XD-PROFILE, R-XD-TWOSEL, R-XD-PBON (the counter pbon_sel3 was 0 on every Kickstart run and every Oracle run; the
    probe on four titles found no CRA/CRB write with PBON), R-XD-LIGHT, R-XD-BLINK, R-XD-525, R-XD-HOTPLUG (Francesco's).
  - P3's obligations from Gate 2 stand: a board status-line field for the counters twosel and pbon_sel3; an XD-ON board image
    announces itself in its banner/name (_img_cfg token above src/hal/rpi4/CMakeLists.txt:479).

8. Tag, merge, delivery
  - No tag, no Reference change. Branch r0570-gate0 into main with --no-ff, citing his words; main was at 74e5a65c, the merge-tree clean.
  - No delivery: the shipped image is unchanged.
  - Next: P2 (the drives on the board and the configuration), at Gate 0.

9. After the merge (recorded 2026-11-24 by the follow-up commit on main)
  - The merge commit 4f87ec40 (main 74e5a65c, which had not moved, plus r0570-gate0 at 401f42e1, the freeze commit; --no-ff; its tree equals
    the branch's: git diff 401f42e1 4f87ec40 lists nothing). Pushed: main and r0570-gate0.
  - The full verify on a clean clone of 4f87ec40 (/home/francesco/aminds-build/r0570-freeze-verify, cloned from /home/francesco/projects/Aminds,
    git status empty), `cmake -B build-verify`, `TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 cmake --build build-verify -j3 --target
    verify` under flock -x /home/francesco/aminds-build/.timing.lock, alone: QUEUED and START 20:46:19, END 22:24:29. VERIFY_EXIT=0,
    34,908 [PASS], 0 [FAIL], 2 [SKIP] (by design, as at Gate 3). 34,908 = 34,923 - 15, the 15 lines of the retired check_xd_hunks.sh: the
    count predicted in section 5, exact. R0536 T10 and T11 and R0541 T-WAKE-LAT passed at the first run; no rerun. Log
    /home/francesco/aminds-build/r0570-freeze-verify1.log (50,954 lines, sha256 4f2e85433ff80eb84c72bd09c57185a8f105bd71d85402470ba31b6184bcd42b).
    The clone was removed afterwards.
  - The shipped image rebuilt from 4f87ec40 by releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh, from a git archive outside
    every work tree (output /home/francesco/aminds-build/r0570-ship-merge.out): "R0569 SHIPPED: ALL CHECKS PASS": kernel8.img
    daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a built twice cmp-identical, ELF a84c6bf7...; CONTROL b01d846d... = the
    stacked F; shipped vs control one byte; check_rpi4_boot_image 41 PASS. `cmp` of it against
    /home/francesco/aminds-target-images/kernel8-r0569-shipped/kernel8-r0569-shipped.img: IDENTICAL (no output, exit 0). The delivery
    directory was not touched.

10. Deviations
  1. Gate 5 ran on Opus 5.5, not Sonnet (the model the subagent was given): a recorded rule-14 deviation.
  2. This record is .txt (the session cannot write .md files).
  3. The freeze commit changes CMakeLists.txt (the retirement, section 5); the identity of the images is unaffected (the verify list is not
     a build input of any image), and the verify's count changes by -15 as section 5 computes.
  4. Spec 12.9 is not discharged in this release, by his word (section 6).
