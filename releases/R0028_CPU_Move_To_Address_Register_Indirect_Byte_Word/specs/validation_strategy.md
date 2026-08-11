# Technical Specification — Validation Strategy
Release: R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 74 new checks,
294 total in this suite), 18 tests per size (36 total), mirroring
R0026's own 18-test structure narrowed to byte/word:

- basic store correctness at each size; the address register itself
  proven unchanged; the source register proven unchanged
- N/Z boundaries (computed from the narrow source value); V/C
  unconditionally cleared; X unaffected both states; system byte
  unaffected
- full register-and-memory isolation (`poison_registers`, with the
  destination address register overridden to a valid address so the
  write succeeds)
- A7 aliasing on the DESTINATION side, verified in BOTH user mode
  (`usp`) and supervisor mode (`ssp`), at each size
- a failed Memory write (out-of-range address), confirmed via full
  `memcmp` to leave BOTH `cpu` AND `memory` completely unmodified, at
  each size
- misdecode regression at each size, two shapes: a MOVEA/reserved-
  shaped opcode (destination mode `001`, reusing R0009's own byte and
  word constants directly) and a memory-to-memory-shaped opcode
  (source mode `010`, this Release's own new constants)
- determinism, and reproducibility across four instructions writing
  from different source registers to four different addresses, at
  each size

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2140
across all twenty suites (294 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0028 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0028 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 26th consecutive Release. `am_memory.h`/
`.c` are untouched by this Release specifically (the first MOVE
address-register-indirect Release to add no new Memory primitive),
re-confirming R0027's own `am_memory_write8` and R0004's own
`am_memory_write16` needed no modification for this reuse.

## The property requiring hand-verification beyond automated testing

No new correctness-critical property is introduced by this Release
(see `specs/accuracy_classification.md`) - the properties this
Release depends on (`read_address_register`'s A7 resolution,
`am_memory_write8`/`write16`'s bounds-check-before-write ordering)
were already hand-verified during R0025's and R0027's own Gate 4 work
respectively, and are re-exercised, not re-verified from scratch, by
this Release's own tests.
