# R0295 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_tas.c` (42 checks):

- TAS Dn: basic bit-7 setting, the load-bearing "flags reflect
  original value, not the post-modification result" check, the zero-
  operand case (bit 7 still set, Z set from the ORIGINAL zero), the
  already-negative case (idempotent), V/C unconditionally cleared,
  X unaffected in both starting states, register isolation, misdecode
  regression (including the load-bearing ILLEGAL non-collision
  check), determinism.
- TAS memory forms: (An), (An)+, -(An), (d16,An), (d8,An,Xn),
  (xxx).W, (xxx).L, each confirmed to compute and write back through
  memory correctly; (An) additionally covers a fallible-read leaves-
  everything-unchanged test.

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `RTR` (`0x4E77`) canary opcode in
place of TAS's own now-real `0x4AC0`.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (65 test executables including `test_cpu_tas`
itself), confirming no prior Release's behavior changed.
