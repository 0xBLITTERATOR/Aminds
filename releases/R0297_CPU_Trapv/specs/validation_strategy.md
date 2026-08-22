# R0297 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_trapv.c` (13 checks):

- V clear: genuine no-op, confirmed via the stack pointer remaining
  completely untouched (no exception frame ever written) and `sr`
  itself unchanged.
- V set: vector 7 raised, `pc` loaded from the handler address,
  Supervisor mode entered, and the pushed frame's own contents
  (pushed `pc` = address of the NEXT instruction, pushed `sr` still
  showing `V` set) directly verified.
- Misdecode regression against TRAP's own opcode range and RTR's own
  adjacent opcode.
- Determinism across two identical instances.

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `STOP` (`0x4E72`) canary opcode
in place of TRAPV's own now-real `0x4E76`.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (67 test executables including
`test_cpu_trapv` itself), confirming no prior Release's behavior
changed.
