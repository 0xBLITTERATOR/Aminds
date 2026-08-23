# R0335 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_cmpi.c` — 24 test
functions, 48 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b7c`, a representative sample of 9 of the 24
forms (18 checks, all passing on the first run) covering every
addressing mode at least once, spread across sizes, explicitly
confirming `w=0` throughout — CMPI's own read-only `op #,M` shape.

No other pre-existing test file was touched. All 20,962 checks across
the full `verify` target pass, including the 20,896 from before this
Release plus this Release's own 66 (48 + 18) new checks.
