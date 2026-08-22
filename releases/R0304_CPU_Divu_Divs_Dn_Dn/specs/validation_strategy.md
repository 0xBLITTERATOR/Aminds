# R0304 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_divu_divs.c` (61 checks):

- DIVU.W: basic division, unsigned divisor interpretation, zero-
  divisor trap (vector 5, dividend left unchanged), quotient-overflow
  abort (Dx unchanged, V set, N/Z untouched, poisoned N confirmed
  untouched) AND the exact boundary (widest still-valid quotient does
  NOT overflow), N from the quotient's own bit 15 (not the packed
  register's bit 31, verified with a quotient/remainder pair where
  they would disagree), Z from a zero quotient, C always cleared, X
  unaffected, register isolation, misdecode regression (against OR
  and DIVS), determinism.
- DIVS.W: basic division, signed divisor interpretation, two-negative-
  operands producing a positive quotient (with the correct
  dividend-sign remainder), zero-divisor trap, quotient-overflow
  abort at both the positive and negative boundary, the INT32_MIN/-1
  guaranteed-overflow case (verifying no undefined behavior is
  invoked), X unaffected, misdecode regression, determinism.

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `DIVU.W (A0),D0` (`0x80D0`)
canary opcode in place of DIVU.W Dy,Dx's own now-real `0x80C0`.

## OR Misdecode-Regression Correction Verification

`test_cpu_or.c`'s 51 dedicated `test_or_*_does_not_misdecode_
opmode_011_shaped_opcode` functions are rebuilt and re-run, each now
poisoning `D0` to `5` before executing the opcode (so `DIVU.W D0,D0`
divides `5/5` cleanly — quotient 1, remainder 0 — rather than
dividing by zero) and asserting `AM_OK` plus the computed result
instead of `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (69 test executables including
`test_cpu_divu_divs` itself), confirming no prior Release's behavior
changed beyond the three intentional corrections.
