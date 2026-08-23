# R0336 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_moveq.c` — 3 test
functions, 6 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b7d`, 1 form, 2 checks, all passing on the
first run.

No other pre-existing test file was touched. All 20,970 checks across
the full `verify` target pass, including the 20,962 from before this
Release plus this Release's own 8 (6 + 2) new checks.
