# R0337 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_addq_subq.c` — 52 test
functions, 104 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b7e`, a representative sample of 24 of the
52 forms (48 checks, all passing on the first run) covering every
addressing mode at least once for both mnemonics, with all four
`op #,An` forms measured exhaustively — confirming the ADDQ-vs-SUBQ
Word `op #,An` asymmetry directly against real bus behaviour.

No other pre-existing test file was touched. All 21,122 checks across
the full `verify` target pass, including the 20,970 from before this
Release plus this Release's own 152 (104 + 48) new checks.
