# R0316 — Validation Strategy

## Comment-Shape Check Before Running the Script

All eight mnemonics' own memory-form handlers were checked for a
multi-line trailing comment on the read-failure path (the shape
R0315's own fix addressed for CLR). None found - all use the standard
single-line convention. The corrected script was still used (the
safe default), but this confirms the fix was precautionary for this
specific batch.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written. Zero failures.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_shift_rotate.c` (17 checks
across 7 test functions): plain-AI odd-destination traps for ASL,
ASR, LSL, ROL, and ROXL (representative of the family's own identical
Memory-access shape - ASR/LSR/ROR/ROXR differ only in bit direction,
not structure), with ASL's own test additionally confirming the trap
fires before any write; a DI-form computed-address distinction test
for ASL; even-address non-interference.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (80 test executables including
`test_cpu_address_error_shift_rotate` itself).
