# R0333 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_addi_subi.c` — 48 test
functions, 96 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b7`, a representative sample of 16 of the 48
forms (32 checks, all passing on the first run) covering every
addressing mode at least once for both ADDI and SUBI, spread across
sizes.

No other pre-existing test file was touched. All 20,706 checks across
the full `verify` target pass, including the 20,578 from before this
Release plus this Release's own 128 (96 + 32) new checks.
