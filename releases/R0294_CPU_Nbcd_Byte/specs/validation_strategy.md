# R0294 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_nbcd.c` (40 checks):

- NBCD Dn: the true no-op (operand=0, X=0), a nonzero-operand
  decimal-wraparound case, X-as-input, sticky-Z in both directions,
  register isolation, misdecode regression (including the load-
  bearing SWAP/EXT non-collision check), determinism.
- NBCD memory forms: (An), (An)+, -(An), (d16,An), (d8,An,Xn),
  (xxx).W, (xxx).L, each confirmed to compute and write back through
  memory correctly; (An) additionally covers a fallible-read leaves-
  everything-unchanged test.

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `TAS.B Dn` (`0x4AC0`) canary
opcode in place of NBCD's own now-real `0x4800`.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (64 test executables including `test_cpu_nbcd`
itself), confirming no prior Release's behavior changed.
