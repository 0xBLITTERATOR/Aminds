# R0327 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_move.c` — 76 test functions
(one per MOVE.B/W/L or MOVEA.W/L form this batch attached), 152 checks,
all passing on the first run. Expected `n(r/w)` values transcribed
independently for the test (Manifest Sec 6.4 double-entry discipline),
not copied from the implementation constants in `am_cpu.c`.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — new
function `test_match_rows_b1`, 21 representative forms (one per
addressing-mode family, both directions where applicable, plus MOVEA),
42 checks, all passing on the first run, confirming actual bus cycles
equal the published documented counts via the existing `--wrap`
instrument.

**One disclosed correction:** `tests/machine/test_cpu_timing_exposure.c`
— `test_an_unattached_trapped_form_reports_unavailable`'s example form
changed from `MOVE.L (An),Dn` (now attached by this batch) to
`CLR.W (An)` (still un-attached; Table 8-6, batch B4). Same assertions,
same test intent; only the example opcode changed.

No other pre-existing test file required correction. All 19,602 checks
across the full `verify` target pass, including the 19,408 from before
this Release plus this Release's own 173 (152 + 21) new checks.
