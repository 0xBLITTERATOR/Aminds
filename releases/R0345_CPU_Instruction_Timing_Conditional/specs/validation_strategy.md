# R0345 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_conditional.c` (new)

Four functions, 49 reachable forms, 98 checks:

- BRA and BSR at both displacement forms (4 forms);
- DBT's single reachable cell and DBRA/DBF's two (3 forms);
- each of the 14 real conditions at all three outcomes (42 forms),
  with the SR flags constructed per condition to force the outcome and
  `D0`'s low word set to force expiry or non-expiry.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

- `test_match_rows_b11` (32 forms): BRA.W, BSR.W, and every DBcc cell
  whose documented `r`/`w` the model really performs.
- `test_conditional_exception_list` (17 forms): X-P8, X-P9, and X-P10
  at every condition that can reach counter expiry — asserting both
  halves (the real count, and the recorded deficit against the
  published figure), so the list is enforced rather than narrated.

The existing `expect_recorded_difference` helper is reused unchanged;
its S-1 wording is correct for all three entries.

### `tests/machine/test_cpu_timing_exposure.c` (the disclosed correction)

`test_bra_is_not_part_of_the_proof_set` →
`test_bra_publishes_its_own_row_not_the_resolver_s`. See the Release
Document's Section 3.

## Sequencing: the frozen test's failure was observed, not assumed

Gate 4 was run with the 18 rows attached and the R0326 test untouched.
It failed with exactly the two assertions that Release had written, and
whose own comment named this batch as their expiry condition. Only then
was the test rewritten, and Gate 4 re-run clean. Same discipline as
R0338/R0342/R0343.

## Why the correction is a rewrite, not a swap

R0327, R0338 and R0342 all retargeted a *placeholder* — an arbitrary
stand-in for "some form that is not yet attached". This one is
different: BRA is the test's subject, and the architectural fact it
asserts (that `handle_bra` and the Bcc resolver are separate code
paths) remains true. Retargeting it to another opcode would have
discarded that assertion; deleting it would have lost R0326's own
finding. It was rewritten to assert the same fact in its new positive
form, with the original comment retained and an update appended.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`, and every prior
`tests/machine/test_cpu_timing_*.c` suite must be empty.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
EXPECTED to be non-empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
