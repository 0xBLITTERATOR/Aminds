# R0332 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_cmp.c` — 57 test
functions, 114 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b6`, a representative sample of 28 of the 57
forms (56 checks, all passing on the first run) covering every
addressing mode at least once for both CMP and CMPA, plus every
register-direct self case exhaustively at every applicable size — the
strongest available confirmation that Table 8-4's own CMP/CMPA row
genuinely carries no `**` bump on its Long line, directly measured
against real bus behaviour rather than only argued from the printed
table text.

No other pre-existing test file was touched. All 20,578 checks across
the full `verify` target pass, including the 20,408 from before this
Release plus this Release's own 170 (114 + 56) new checks.
