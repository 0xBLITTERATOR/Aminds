# R0346 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_jmp_jsr_lea_pea.c` — four
test functions, 28 forms, 56 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — two new
functions: `test_match_rows_b12` (24 forms) and
`test_table_8_10_prefetch_exception_list` (4 forms, X-P11), 52 checks,
first-run clean. The existing `expect_recorded_difference` helper was
reused unchanged.

**No other pre-existing test file was touched.**
`tests/machine/test_cpu_timing_exposure.c` is at zero diff — no
placeholder swap was due, since `CMPM.W (An)+,(An)+` belongs to Table
8-11, which this Release does not touch.

All 22,857 checks across the full `verify` target pass — 22,749 from
before this Release plus this Release's own 108 (56 + 52).
