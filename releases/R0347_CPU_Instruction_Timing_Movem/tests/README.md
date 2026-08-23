# R0347 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_movem.c` — four test
functions, 28 forms asserted at three register counts each (n = 1, 8,
16), 168 checks, all passing on the first run. The published `kind` is
asserted by name, so a `CONVENTION` row published as `EXACT` fails.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — two new
functions (`test_match_rows_b13`, 12 R→M forms; and
`test_movem_extra_read_exception_list`, 16 M→R forms) plus a **new
helper** `expect_movem_extra_read_difference`, 80 checks, first-run
clean.

The new helper exists because the existing `expect_recorded_difference`
names S-1's fetch-ahead as the cause of the deficit. That is wrong for
MOVEM: the missing read is the MC68000's own extra word beyond the last
register transferred, a transfer-loop behaviour rather than instruction
prefetch. Reusing the S-1 helper would have written a false attribution
into all 32 assertion messages — the same trap R0340 avoided for TAS.

**No other pre-existing test file was touched.**
`tests/machine/test_cpu_timing_exposure.c` is at zero diff — no
placeholder swap was due, since `CMPM.W (An)+,(An)+` belongs to Table
8-11.

All 23,105 checks across the full `verify` target pass — 22,857 from
before this Release plus this Release's own 248 (168 + 80).
