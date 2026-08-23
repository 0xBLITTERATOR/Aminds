# R0348 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_multiprecision.c` (new)

Four functions grouped by family, all 19 forms, 38 checks.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

`test_match_rows_b14`: all 19 forms, exhaustively — every one a MATCH
row. 38 checks. No exception-list function is needed for this table,
which is itself the result being recorded.

### `tests/machine/test_cpu_timing_exposure.c` (the disclosed swap)

Three call sites moved from `CMPM.W (An)+,(An)+` to `MULU.W (An),D0`.

## Sequencing: the failure was observed first

The 19 rows were implemented and Gate 4 run **before** the swap. It
failed with two hard failures in `test_cpu_timing_exposure.c`, and the
third affected test — in `test_cpu_timing_access_count.c`, which
`verify` never reached because the recipe stops at the first failing
command — was run directly and failed too. Only then was the swap
applied and Gate 4 re-run clean.

## The successor's two constraints, recorded in the tests

The replacement could not be any un-attached form:

1. **Word or long.** The trapped-form test needs an access that really
   faults at an odd address; a byte access never does.
2. **Longevity.** `MULU.W (An)` sits in Table 8-4's starred residue,
   the campaign's final batch, so no further swap is due until then.

Both reasons are now written into the test comments themselves, so the
batch that eventually retires `MULU.W (An)` inherits the constraint
rather than rediscovering it — the failure mode this obligation has
had at every previous hop.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`, and every prior
`tests/machine/test_cpu_timing_*.c` suite must be empty.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
EXPECTED to be non-empty — the disclosed swap and the new cross-check.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
