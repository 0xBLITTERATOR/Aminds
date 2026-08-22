# R0318 — Validation Strategy

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_eor_addq_subq.c` (15 checks
across 6 test functions): EOR.W's own reversed-role trap, confirmed
to fire before any write (destination byte read back unchanged);
ADDQ.W, ADDQ.L, SUBQ.W odd-destination traps, with SUBQ's own test
additionally confirming the pre-write property; EOR's own DI-form
computed-address distinction; even-address non-interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (82 test executables including
`test_cpu_address_error_eor_addq_subq` itself).
