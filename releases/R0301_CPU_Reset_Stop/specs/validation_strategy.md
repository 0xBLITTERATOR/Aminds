# R0301 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_reset_stop.c` (20 checks):

- RESET: basic (every register completely unchanged beyond `pc`),
  and Supervisor-mode enforcement (Privilege Violation raised
  correctly, confirmed via the actual vector-8 handler address and
  Supervisor bit).
- STOP: the full `sr` load from the immediate operand (an arbitrary
  value, not a boundary case, since the load itself is a simple copy
  with no computation involved), Supervisor-mode enforcement, and a
  dedicated test confirming the privilege check runs BEFORE the
  immediate word is ever read.
- Misdecode regression (RESET vs STOP vs RTE), determinism.

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `DIVU.W Dy,Dx` (`0x80C0`) canary
opcode in place of STOP's own now-real `0x4E72`.

## Self-Caught Test Bug

An early version of `test_reset_requires_supervisor_mode` placed
RESET's own opcode at address `0x20` while also writing vector 8's
own table entry at `8*4 = 32 = 0x20` — the SAME address, causing the
vector-table write to silently overwrite the just-written opcode.
Caught immediately by two failing assertions on the first run
(`pc`/`sr` reflecting stale state rather than the Privilege Violation
entry) and corrected by moving the opcode to `0x120`.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (70 test executables including
`test_cpu_reset_stop` itself), confirming no prior Release's behavior
changed.
