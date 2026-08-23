# R0347 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_movem.c` (new)

Four functions (one per size × direction), 28 forms, **each asserted at
three register counts — n = 1, 8 and 16** — 168 checks. The published
`kind` is asserted by name alongside the numbers, so a `CONVENTION` row
published as `EXACT` would fail.

**Why three counts and not one.** A single count cannot distinguish a
correct coefficient pair from a wrong one that happens to agree there.
The quarantined `(d16,PC)` cell is the concrete case: printed `4n` and
registered `4+n` both give 4 at n = 1 and diverge only above it.
Testing at n = 1 alone would have hidden the very question this
Release exists to settle.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

- `test_match_rows_b13` — the 12 register-to-memory forms at two
  counts; all MATCH rows.
- `test_movem_extra_read_exception_list` — the 16 memory-to-register
  forms at two counts, asserting X-P12's uniform −1 read.
- `expect_movem_extra_read_difference` — a **new** helper. The existing
  `expect_recorded_difference` names S-1's fetch-ahead as the cause,
  which is wrong here; using it would have written a false attribution
  into every one of those 32 assertion messages. Same reasoning that
  gave TAS its own helper at R0340.

80 checks.

## The quarantine discharge is evidence-led

R0326's proposed values were re-derived against measurement rather than
accepted: at n = 8 the printed reading of MOVEM.L M→R `(An)+` would
have the model performing 18 reads against a documented 11 — real
exceeding documented, a direction no prefetch simplification can
produce — while the registered value yields the uniform −1 that all
sixteen M→R forms show. See `instruction_timing_movem_semantics.md`
Sec 4.1 for both cells.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`,
`tests/machine/test_cpu_timing_exposure.c` and every prior
`tests/machine/test_cpu_timing_*.c` suite must be empty. No placeholder
swap is due — `CMPM.W (An)+,(An)+` belongs to Table 8-11.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
