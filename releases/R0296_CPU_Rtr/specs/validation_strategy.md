# R0296 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_rtr.c` (15 checks):

- Basic pop-and-restore (pc from the popped longword, all five CCR
  bits from the popped word's own low byte, stack pointer advances by
  6).
- System byte completely untouched (Trace/Supervisor/IPL preserved
  through the operation, unlike RTE).
- Reserved bits of the popped word's own high byte discarded, never
  merged into the system byte.
- The load-bearing register-access check: `ssp` deliberately poisoned,
  confirming RTR succeeds via `usp` alone.
- Both fallible pop steps (ccr, pc) confirmed to leave `cpu` completely
  unchanged on failure, including a pc-pop failure after a successful
  ccr-pop (no partial commit).
- Determinism across two identical instances.

## Canary-Opcode Correction Verification

`test_cpu_instruction_cycle.c` and `test_cpu_exception.c` are rebuilt
and re-run as part of the full `verify` target, confirming both
continue to pass using the corrected `TRAPV` (`0x4E76`) canary opcode
in place of RTR's own now-real `0x4E77`.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (66 test executables including `test_cpu_rtr`
itself), confirming no prior Release's behavior changed.
