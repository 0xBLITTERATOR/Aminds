R0570 GATE 3 - THE FULL VERIFY
==============================

Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent; effort as configured (~/.claude/settings.json
modelSettings claude-opus-5-5 effortLevel "high"; the repository's .claude/settings.json carries no model pin), as gate3_record.md states.
Recipe (R0566's and R0567's, releases/R0567_USB_Board_Probe/docs/gate3_a1/verify_record.md), on a clean clone outside the work tree,
ALONE, under the host's timing lock:
  flock -x /home/francesco/aminds-build/.timing.lock, then
  git clone -q --no-checkout /home/francesco/aminds-build/r0570-gate0-wt /home/francesco/aminds-build/r0570-verify<N>
  git -C <clone> checkout -q --detach <commit>     (git status --porcelain: 0 lines)
  cd <clone> && cmake -B build-verify
  TMPDIR=/home/francesco/aminds-build/tmp nice -n 19 cmake --build build-verify -j3 --target verify
Nothing else heavy ran on the host during each attempt (the identity proof, the mutants, the Oracle, the Kickstart probe, the timed
re-measure and check_cck_structure ran before them, under the same lock, never beside them).

ATTEMPT 1 - c856156b, /home/francesco/aminds-build/r0570-verify1
  QUEUED 2026-11-24 11:30:09; START 11:30:09; END 11:54:31; VERIFY_EXIT=2
  stopped at R0567's release-local check_usbp_structure.sh (a): "BAD src/hal/rpi4/CMakeLists.txt: without its AM_USB_PROBE blocks the
    file is not the base (first difference at base :780: 'if(AMINDS_DISK_MENU)')" - R0570's adjacent AMINDS_EXT_DRIVES block read as
    foreign. 32,607 [PASS] lines and that one [FAIL] at the stop.
  log: /home/francesco/aminds-build/r0570-verify1.log (47,125 lines, sha256 cc4f5d7fa8d782eaa15cad3a12765d09cf6a66e49e82b218ed1bca5923ee560c)
  the cause: a check of a frozen release that the Gate 3 structure sweep (tests/check_*.sh) had not covered. Amended where it lives by
    the declared-layer mechanism (it reverse-applies R0570's pinned declared patch first); the 83 script commands verify runs after it
    pre-scanned in the work tree under the lock: one more failure, R0543's mutate_default_flip.sh (its scratch copy lacked R0570's
    declared directory), amended, 76 of 76 killed; R0536's runner likewise. Commit 0651f076. (gate3_record.md V17.)

ATTEMPT 2 - 0651f076, /home/francesco/aminds-build/r0570-verify2
  QUEUED 2026-11-24 12:42:32; START 12:42:32; END 14:00:57; VERIFY_EXIT=2
  stopped at R0570's OWN first echo line in CMakeLists.txt: "/bin/sh: 1: Syntax error: Unterminated quoted string" - the line held an
    apostrophe ("D-PBON's") and parentheses. 34,116 [PASS] lines, NO [FAIL] line: every command before it had passed, among them R0567's
    amended check and the whole stretch attempt 1 never reached.
  log: /home/francesco/aminds-build/r0570-verify2.log (49,810 lines, sha256 549cd3b0d0b7e41497f244547624efba626dee329253df6b1d083468e81e9574)
  the cause: a test-authoring bug of this Gate (gate3_record.md T9), a different cause from attempt 1's. The three R0570 echo lines now
    carry neither character, as no other release's does. Commit a2fecd8c. The identity proof was rerun on a2fecd8c first (PASS, 29 of
    29; identity_record.md, second run), then attempt 3.

ATTEMPT 3 - a2fecd8c, /home/francesco/aminds-build/r0570-verify3     THE VERDICT
  clone HEAD a2fecd8c0b457a48ea45634fd739cebba9dd09f1; git status --porcelain: 0 lines
  QUEUED 2026-11-24 14:03:01; START 14:03:01 (load 2.15 1.83 1.67); END 2026-11-24 15:42:15
  VERIFY_EXIT=0
  lines beginning [FAIL] (with or without indentation): 0
  lines containing [PASS]: 34,923
  [SKIP] lines: 2, both by design and the same as R0566's and R0567's: R0536's B14 (BAR_KSMP_BUILD_DIR not set) and R0534's S1 (no ELF
    given)
  the host-timing tests passed at the first run: R0536 T10 ("T10 PASS: Part A 18 lines chk=0 to=0; 1 window(s) checked; dead=0x0 at the
    end") and T11 ("T11 PASS"); R0541 T-WAKE-LAT ("[PASS] real: p90 417 ns below 550 ns"): no rerun needed
  log: /home/francesco/aminds-build/r0570-verify3.log (50,972 lines, sha256 b18b7106238e1300a2a195819d0c4b23abe67c7ce0c8516f90309876952452c7)

THE COUNT: 34,923 = 34,772 (R0567's Gate 3 count; that main at 74e5a65c, the base, adds no verify line to it is the section-by-section measurement below)
  + 128 (R0570 test_xd_units, the "Running R0570 DF1-DF3 as machine profiles" command)
  +   5 (R0570 the XD layouts: test_xd_layout and test_cores_xd_layout)
  +  15 (R0570 check_xd_hunks.sh, the release-local hunk check, retired at the freeze)
  +   1 (R0452 check_disk_sense_structure.sh, its new clause (5): 4 -> 5)
  +   2 (R0467 check_drive_event_closure.sh, its new clauses (6) and (7): 6 -> 8)
  Measured section by section against /home/francesco/aminds-build/r0567-a1-verify1.log: no other command's [PASS] count moved (the
  amended clauses of check_bus_discipline.sh (8)(c), check_hash_coverage.sh (4), check_component_observation.sh R9, check_cores_default.sh
  CD1/CD7, check_smp_barrier.sh B12 and tests/r0542_frozen_view.py changed what their existing lines assert, not how many there are).
  Predicted before attempt 3 as 34,772 + 151 = 34,923.

Verify failed twice for a non-timing reason: YES in the letter (attempts 1 and 2), with two DIFFERENT causes, each found, recorded and
fixed in the tree (attempt 1 a frozen release's check not covered by the sweep, attempt 2 this Gate's own echo line); no failure
repeated. Attempt 3, on the fixed commit, is the verdict: PASS. Recorded for the orchestrating session's judgement rather than hidden.
The disabled tests r0570_mutants, r0570_identity, r0570_kickstart, r0570_oracle and r0570_hotloop are NOT part of verify (heavy or
reading the ROM); their runs are in mutants_record.md, identity_record.md, kickstart_record.md, oracle_record.md, hotloop_record.md.
