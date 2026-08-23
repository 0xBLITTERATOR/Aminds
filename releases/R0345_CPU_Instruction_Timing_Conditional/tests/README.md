# R0345 — Test Contribution

**New file:** `tests/machine/test_cpu_timing_conditional.c` — four test
functions, 49 reachable forms, 98 checks, all passing on the first run.

**Extended:** `tests/machine/test_cpu_timing_access_count.c` — two new
functions: `test_match_rows_b11` (32 forms) and
`test_conditional_exception_list` (17 forms), 96 checks, first-run
clean. The existing `expect_recorded_difference` helper was reused
unchanged — its "the fetch-ahead S-1 does not model" wording is correct
for X-P8/X-P9/X-P10, unlike TAS at R0340 which needed its own.

**Corrected (disclosed):** `tests/machine/test_cpu_timing_exposure.c` —
`test_bra_is_not_part_of_the_proof_set` rewritten as
`test_bra_publishes_its_own_row_not_the_resolver_s`. R0326's own
comment named this batch as the test's expiry condition; Gate 4 was run
before touching it and failed exactly as that comment predicted. The
test was rewritten rather than retargeted, because BRA is its subject
rather than an arbitrary placeholder — see the Release Document's
Section 3.

All 22,749 checks across the full `verify` target pass — 22,555 from
before this Release plus this Release's own 194 (98 + 96).
