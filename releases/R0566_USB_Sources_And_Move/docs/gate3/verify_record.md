R0566 GATE 3 - THE FULL VERIFY (P-3 (d); AT-7, AT-8)
====================================================

Model in force: Opus 5.5 (claude-opus-5-5), gate-new-mechanism-implementation (his Q10 a).

Recipe (spec 4.3 (d), R0564's and R0563's freeze recipe), on a clean clone outside the work tree:
  git clone --no-checkout /home/francesco/aminds-build/r0566-gate0-wt /home/francesco/aminds-build/r0566-verify
  git -C /home/francesco/aminds-build/r0566-verify checkout --detach 0e772274     (git status --porcelain: empty)
  cd /home/francesco/aminds-build/r0566-verify && cmake -B build-verify
  TMPDIR=/home/francesco/aminds-build/tmp flock -x /home/francesco/aminds-build/.timing.lock nice -n 19 cmake --build build-verify -j3 --target verify
Run alone: before it, ps showed no other verify on the host (R0565's had ended at 18:03:55); none started during it.

R = 0e772274 (the code commit)
  START 18:13:06, END 19:47:05 (2026-11-22)
  VERIFY_EXIT=0
  lines beginning [FAIL] (with or without indentation): 0
  lines containing [PASS]: 33933 (33932 of them beginning "  [PASS]")
  [SKIP] lines: 2, both by design and the same as at B: R0536's B14 (BAR_KSMP_BUILD_DIR not set) and R0534's S1 (no ELF given)
  the host-timing tests R0536 T10 and T11 passed at the first run (T10 "Part A 18 lines chk=0 to=0"; T11 "T11 PASS"): no re-run
  log: /home/francesco/aminds-build/r0566-verify.log (49556 lines, sha256 f4c8c5206399be03959ab6d4d48f75776064a59ca1a1ab387d5a41cb7a4a0a2b; outside the repository)

AT-7, the freestanding syntax check inside verify (log lines 45868-45878): all ten units compile freestanding from src/hal/usbhid/
  (am_kbd_state, am_packetizer, am_keymap, am_hid_report, am_hid_mount, am_mouse_report, am_hid_descriptor, am_pad_report, and by
  his D4 a am_hostmap and am_pad_quirk), then "[PASS] the input driver and RP2040 firmware logic compile freestanding".
R0566's four verify commands (log lines 45879-45904): check_usbhid_move.sh 8 [PASS] (P0, M1-M7), --selftest 15 [PASS] (the
  unmutated copy, 13 mutants, the summary): 23 [PASS] lines added by spec 2.5's commands.

B = 4e700201 (the base, not a freeze commit, so its count is measured the same way, spec 4.3 (d))
  The same recipe on a clean clone of B: /home/francesco/aminds-build/r0566-verify-b, checkout --detach 4e700201 (status empty).
  Attempt 1 (19:47:32-20:09:09): VERIFY_EXIT=2. It stopped at R0536's host tests: "[FAIL] T10 (rc 1)", "T10 window at field 64:
    to=2/0 dead=0x3 ... BAD" - the known host-timing flake of an unchanged test (R0563's freeze met it under load; R0566 touches
    neither smp_bar.c nor the test). T11 in the same run passed. Log kept outside the repository:
    /home/francesco/aminds-build/r0566-verify-b.attempt1-r0536t10.log (sha256 ce979dbdb5a8f5f1...).
    Another session's verify (R0565's freeze verify) started on the host as attempt 1 ended; by the host rule, the T10 re-run and
    the second verify were queued behind the same timing lock (flock -x /home/francesco/aminds-build/.timing.lock), so each ran
    alone after it.
  T10 re-run alone (releases/R0536_Barrier_Instrument/tests/host/run_unit_tests.sh, 20:25): "T10 PASS: Part A 18 lines chk=0 to=0;
    1 window(s) checked; dead=0x0 at the end", T11 PASS, "UNIT TESTS PASS", exit 0.
  Attempt 2, the verify once more (20:25:27-22:20:46), the same clone and build tree:
    VERIFY_EXIT=0
    lines beginning [FAIL]: 0
    lines containing [PASS]: 33910
    [SKIP] lines: 2 (the same two as at R)
    T10 passed (log line 45795)
    log: /home/francesco/aminds-build/r0566-verify-b.log (48616 lines, sha256 ec00d0c9788cb6c3da3d7e1a07a1701a723323ab8a79e3f793e10d8723ecb0f2)
  T10 failed once (B, attempt 1) and passed on its re-run and in attempt 2; it did not fail twice. At R it passed at the first run.

THE COMPARISON (spec 4.3 (d)): R's [PASS] count 33933 = B's 33910 + 23, the 23 lines spec 2.5's four commands add (8 + 15).
The [PASS] lines themselves, compared (both logs, the clone path made one token, every number one token, sorted): R adds
exactly R0566's 23 lines; row (d)'s line differs in its text only (spec 2.6: "57 rows since R0564 ..." -> "59 rows since R0566
..."); and R0562 A T-DIFF's four "the memory and the drive equal by their byte FNV (x, y)" lines carry different hex values in the
two runs. That last difference is not R0566's: test_digest_skip.c:239-240 hashes the raw structs M.memory and M.drive, which hold
pointers (am_memory_t's bus pointer, am_drive_t's medium pointer), so the values follow the process's addresses (ASLR) from run to
run; the check compares the two arms inside one run, and it passes in both. No other [PASS] line differs. AT-8: PASS.
