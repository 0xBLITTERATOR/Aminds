# Technical Specification — Validation Strategy
Release: R0030_CPU_Move_Postincrement_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 38 new checks,
365 total in this suite), 17 tests:

- basic store correctness, with a single sharp test proving BOTH the
  pre-increment store address AND the post-write increment amount
- source register proven unchanged; N/Z boundaries; V/C
  unconditionally cleared; X unaffected both states; system byte
  unaffected
- full register-and-memory isolation (`poison_registers`, with the
  destination address register overridden to a valid address so the
  write succeeds), the address register's own post-increment value
  explicitly checked
- A7 aliasing on BOTH the read (of the current address) and write-
  back (of the incremented address) side, verified in BOTH user mode
  (`usp`) and supervisor mode (`ssp`)
- a failed Memory write (out-of-range address), confirmed via full
  `memcmp` to leave BOTH `cpu` AND `memory` completely unmodified,
  INCLUDING the address register (not incremented on failure)
- misdecode regression, two kinds: a MOVEA-shaped opcode (destination
  mode `001`, reusing R0008's own `OPCODE_MOVEA_L_D0_A0` constant) and
  a proof that R0026's own already-real sibling opcode (mode `010`)
  continues to decode correctly and is unaffected by this Release's
  own new row
- determinism, and a dedicated "walks through memory" test executing
  four instructions against the SAME address register, writing four
  sequential values - the write-side mirror of R0029's own
  quintessential postincrement use-case test

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2211
across all twenty suites (365 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0030 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0030 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 28th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_write32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

No new correctness-critical property is introduced by this Release
(see `specs/accuracy_classification.md`) - the properties this Release
depends on (`read_address_register`'s and `write_address_register`'s
own A7 resolution, `am_memory_write32`'s bounds-check-before-write
ordering) were already hand-verified during R0025's, R0026's, and
R0029's own Gate 4 work respectively. This Release's own Gate 4 work
instead hand-traced the COMBINATION: confirming
`handle_move_l_dn_pi`'s own source calls `write_address_register`
only after `am_memory_write32` returns `AM_OK`, using the `address`
local computed BEFORE the write - not a value that could have already
been mutated.
