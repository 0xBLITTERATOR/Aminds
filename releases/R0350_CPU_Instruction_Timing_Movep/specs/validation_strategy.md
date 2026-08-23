# R0350 — Validation Strategy

## Required Host-Side Automated Validation

- `tests/machine/test_cpu_timing_movep.c` (new): one function, four
  forms, 8 checks.
- `test_cpu_timing_access_count.c`, extended with
  `test_match_rows_b16`: all four forms, 8 checks — every one a MATCH
  row.

## Why the measurement mattered here

MOVEP's documented `r`/`w` are byte counts while every other table in
the campaign counts words. Publishing the printed figures without
checking would have produced values that happened to be right, but for
a reason nobody had verified. The cross-check confirms the byte reading
directly against the instrumented bus.

## Zero-diff confirmation

The usual list must be empty; `test_cpu_timing_exposure.c` included.
No placeholder swap is due.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
