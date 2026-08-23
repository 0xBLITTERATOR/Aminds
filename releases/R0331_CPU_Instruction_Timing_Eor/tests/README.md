# R0331 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_eor.c` — 24 test
functions, 48 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b5`, **all 24 forms exhaustively** (not a
sample, unlike B2-B4's own extensions), 48 checks, all passing on the
first run — the strongest available confirmation that the `***`-marked
`EOR Dn,Dn` cell is genuinely a standalone value, directly measured at
every size rather than only argued from the footnote's text.

No other pre-existing test file was touched. All 20,408 checks across
the full `verify` target pass, including the 20,312 from before this
Release plus this Release's own 96 (48 + 48) new checks.
