# R0350 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_movep.c` — one test
function, four forms, 8 checks, first-run clean.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` —
`test_match_rows_b16`, all four forms, 8 checks, first-run clean. Every
one a MATCH row.

No pre-existing test file was modified;
`tests/machine/test_cpu_timing_exposure.c` is at zero diff.

All 23,426 checks across the full `verify` target pass — 23,410 from
before this Release plus this Release's own 16.
