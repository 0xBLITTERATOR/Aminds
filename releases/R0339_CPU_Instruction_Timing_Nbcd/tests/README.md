# R0339 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_nbcd.c` — 8 test
functions, 16 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b8b`, all 8 forms exhaustively (16 checks,
all passing on the first run).

No other pre-existing test file was touched. All 21,410 checks across
the full `verify` target pass, including the 21,378 from before this
Release plus this Release's own 32 (16 + 16) new checks.
