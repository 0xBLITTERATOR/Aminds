# R0319 — Validation Strategy

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_mul_div_chk.c` (18 checks
across 7 test functions): odd-source-address traps for all five
mnemonics (MULU, MULS, DIVU, DIVS, CHK), each confirming the
destination register is completely unchanged; a dedicated test
confirming CHK's own read failure raises vector 3 (Address Error),
never vector 6 (CHK bounds), even when the (unread) value would have
been a genuine bounds violation; a DI-form computed-address
distinction test for MULU; even-address non-interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (83 test executables including
`test_cpu_address_error_mul_div_chk` itself).
