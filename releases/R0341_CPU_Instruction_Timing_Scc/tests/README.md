# R0341 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_scc.c` — 30 test
functions, 60 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b8d`, all 30 reachable forms exhaustively
(60 checks, all passing on the first run).

No other pre-existing test file was touched — Scc was never used as a
placeholder opcode by any pre-existing "still un-attached" test.

All 21,555 checks across the full `verify` target pass, including the
21,435 from before this Release plus this Release's own 120 (60 + 60)
new checks.
