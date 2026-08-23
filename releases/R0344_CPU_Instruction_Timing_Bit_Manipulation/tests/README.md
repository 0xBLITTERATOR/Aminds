# R0344 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_bit_manipulation.c` — four
test functions (one per mnemonic), all 68 forms, 136 checks, all
passing on the first run. Asserts the published `kind` by name
alongside the numbers.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b10`, all 68 forms exhaustively (136 checks,
first-run clean). Every row is a MATCH row, starred included: only `n`
is a maximum, `r`/`w` are exact.

**No other pre-existing test file was touched.**
`tests/machine/test_cpu_timing_exposure.c` is at zero diff — no
placeholder swap was due, because the current placeholder
(`CMPM.W (An)+,(An)+`) belongs to Table 8-11, which this Release does
not touch. That was confirmed by the zero diff, not assumed.

All 22,555 checks across the full `verify` target pass — 22,283 from
before this Release plus this Release's own 272 (136 + 136).
