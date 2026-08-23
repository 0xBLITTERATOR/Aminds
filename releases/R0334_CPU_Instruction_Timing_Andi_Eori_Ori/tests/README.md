# R0334 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_andi_eori_ori.c` — 72 test
functions, 144 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b7b`, a representative sample of 23 of the
72 forms (46 checks, all passing on the first run) covering every
addressing mode at least once for all three mnemonics, spread across
sizes, and explicitly including `ANDI.L #,Dn` — this batch's own crux
value, measured directly against real bus behaviour.

No other pre-existing test file was touched. All 20,896 checks across
the full `verify` target pass, including the 20,706 from before this
Release plus this Release's own 190 (144 + 46) new checks.
