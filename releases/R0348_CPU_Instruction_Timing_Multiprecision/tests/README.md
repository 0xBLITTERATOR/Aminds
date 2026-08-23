# R0348 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_multiprecision.c` — four
test functions grouped by family, all 19 forms, 38 checks, all passing
on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` —
`test_match_rows_b14`, all 19 forms exhaustively, 38 checks, first-run
clean. No exception-list function accompanies it: every form matches,
which is this Release's finding rather than an omission.

**Corrected (disclosed):** `tests/machine/test_cpu_timing_exposure.c`
(3 call sites) and `test_cpu_timing_access_count.c` (1 call site) —
placeholder moved from `CMPM.W (An)+,(An)+` to `MULU.W (An),D0`.
Confirmed necessary by an actual pre-swap Gate 4 failure on all three
asserting sites, and sufficient by a post-swap pass with `MULU.W (An)`
still gated 0. The successor's two constraints — word-or-long (a byte
access never faults at an odd address) and longevity (MULU's batch is
the campaign's last) — are now written into the test comments, so the
batch that eventually retires it inherits the reasoning.

All 23,181 checks across the full `verify` target pass — 23,105 from
before this Release plus this Release's own 76 (38 + 38).
