# Technical Specification — Validation Strategy
Release: R0005_CPU_Instruction_Decoding

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_moveq.c` (new file) — same dependency-free
`[PASS]`/`[FAIL]` style as `test_cpu_instruction_cycle.c`, verifying:

- `MOVEQ #5,D5` executes correctly, `pc += 2`;
- MOVEQ targets only its own destination register — every other D
  register, all A registers, USP and SSP are unchanged;
- sign-extension at both boundaries: `#127` (0x7F) → `0x0000007F`,
  `#-128` (0x80) → `0xFFFFFF80`;
- `#0` sets Z; `#-1` (0xFF) sign-extends to `0xFFFFFFFF` (proving
  sign- not zero-extension);
- V and C are unconditionally cleared regardless of prior state or
  operand value;
- X is explicitly proven unaffected in both directions (poisoned set,
  poisoned clear);
- the system byte (Trace, Supervisor, IPL) is unaffected;
- determinism across independently executed instances, and
  repeatability across N MOVEQs;
- the `bit8=1` hardware nuance (opcode `0x7105`, within MOVEQ's own
  nibble but architecturally undefined) is rejected via
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED`, not silently mis-decoded, with a
  full pre/post state comparison proving no partial update.

NULL/uninitialized-argument handling is deliberately **not**
duplicated in this file — it is opcode-independent and already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation (the central claim of this Release)

`tests/machine/test_cpu_instruction_cycle.c` requires **zero source
edits** and its 26 existing checks continue to pass unmodified — the
concrete, automatically re-run proof that introducing the dispatch
table (ADR-0007) did not change NOP's behavior. This is verified two
ways: the test suite itself passing, and `git diff --stat
tests/machine/test_cpu_instruction_cycle.c` showing no changes at all.

`test_machine_skeleton` and `test_cpu_reset` (R0002/R0003) also
continue to pass unmodified.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002) greps
`src/machine/` for `malloc`/`calloc`/`realloc`/`free`; it automatically
covers the new R0005 code with no modification needed.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) established that instruction execution stays a
CPU-subsystem-local primitive, never wired into `am_machine_step`.
This Release's Gate 4 evidence includes an explicit `git diff` check
on both files, confirming that claim still holds after R0005.
