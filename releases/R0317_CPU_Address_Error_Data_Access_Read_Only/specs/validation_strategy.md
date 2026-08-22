# R0317 — Validation Strategy

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_read_only.c` (18 checks across
7 test functions): odd-source-address traps for all five mnemonics
(CMP, MOVEA, ADDA, SUBA, CMPA), each confirming the destination
register (Dn for CMP, An for the rest) is completely unchanged; a
DI-form computed-address distinction test for CMP; even-address
non-interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (81 test executables including
`test_cpu_address_error_read_only` itself).
