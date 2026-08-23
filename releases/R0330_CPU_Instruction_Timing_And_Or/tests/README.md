# R0330 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_and_or.c` — 106 test
functions (52 AND + 54 OR), 212 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b4`, 42 representative forms, 84 checks, all
passing on the first run.

No other pre-existing test file was touched. All 20,312 checks across
the full `verify` target pass, including the 20,016 from before this
Release plus this Release's own 296 (212 + 84) new checks.
