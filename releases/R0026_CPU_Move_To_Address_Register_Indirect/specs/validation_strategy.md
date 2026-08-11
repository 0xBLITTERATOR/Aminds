# Technical Specification — Validation Strategy
Release: R0026_CPU_Move_To_Address_Register_Indirect

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 35 new checks,
160 total in this suite):

- basic store correctness; the address register itself proven
  unchanged
- source register (the value being moved) proven unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register-and-memory isolation (`poison_registers`, with the
  destination address register overridden to a valid address so the
  write succeeds)
- A7 aliasing on the DESTINATION side, verified in BOTH user mode
  (`usp`) and supervisor mode (`ssp`) — the same discipline R0025
  applied to the source side, reused for the destination
- a failed Memory write (out-of-range address), confirmed via full
  `memcmp` to leave BOTH `cpu` AND `memory` completely unmodified —
  the project's first write-path atomicity check requiring the
  Memory-side `memcmp` in addition to the `cpu`-side one
- misdecode regression, two shapes: a MOVEA-shaped opcode
  (destination mode `001`, reusing R0008's own
  `OPCODE_MOVEA_L_D0_A0` constant) and a memory-to-memory-shaped
  opcode (source mode `010`, this Release's own new
  `OPCODE_MOVE_L_AI_AI_SHAPE` constant)
- determinism, and reproducibility across four instructions writing
  from different source registers to four different addresses

NULL/uninitialized-argument handling not duplicated — already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All eighteen other prior test files require **zero source edits** —
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2006
across all twenty suites (160 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0026 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0026 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 24th consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `am_memory_write32`'s own
bounds-check-before-any-byte-write atomicity was hand-traced during
Gate 4 by reading `src/machine/am_memory.c` directly, confirming the
range check (`address + 4u < address || address + 4u >
AM_MEMORY_INTERIM_SIZE`) executes before the first byte is written to
`memory->data`. A compiler cannot catch a partial-write-on-failure bug
by itself, and a test suite alone could plausibly pass even with a
subtly wrong ordering if the specific test addresses happened not to
expose it — manual verification of the guard's own ordering, not just
the test suite's own passing result, was treated as necessary, the
same discipline R0025 applied to `read_address_register`'s own array-
bounds property.
