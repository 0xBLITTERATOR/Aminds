# R0387 — Tests

**No new test file.** Two existing tests were corrected, and the
correction is the interesting part.

`test_cpu_timing_exposure.c` and `test_machine_timed_bus.c` both used
`0xA000` as their "an opcode the dispatcher rejects" sentinel. Both
failed here, correctly, because that stopped being true. Both now
derive the sentinel from the dispatcher and state that the day none
exists, the test should be deleted rather than repaired — see specs/
S-4.

ADR-0018's exact dispatch counts moved with the table: 1,514 rows,
54,024 covered, 11,512 uncovered, all predicted before measured.

The behaviour itself is covered by the reference vectors far better
than a hand-written test could: 5,000 cases, agreeing on all five
dimensions.
