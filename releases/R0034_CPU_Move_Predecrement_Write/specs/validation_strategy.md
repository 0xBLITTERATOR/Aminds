# Technical Specification — Validation Strategy
Release: R0034_CPU_Move_Predecrement_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 38 new checks,
582 total in this suite), 18 tests:

- basic store correctness, with a single sharp test proving decrement-
  before-access on the write side via a poison value left untouched at
  the original address and the real value confirmed at the new address
- source register proven unchanged; N/Z boundaries; V/C
  unconditionally cleared; X unaffected both states; system byte
  unaffected
- full register-and-memory isolation, the destination address
  register's own post-decrement value explicitly checked
- A7 aliasing on BOTH the read (of the current address) and write-
  back (of the decremented address) side, verified in BOTH user mode
  (`usp`) and supervisor mode (`ssp`)
- a failed Memory write exercising the OVERFLOW-aware branch of the
  bounds check (mirroring R0033's own read-side failure test shape),
  confirmed via full `memcmp` to leave BOTH `cpu` AND `memory`
  completely unmodified, INCLUDING the address register (not
  decremented on failure)
- misdecode regression against THREE distinct shapes: MOVEA (mode
  `001`), and non-collision proofs against BOTH R0026's own already-
  real `MOVE.L Dn,(An)` (mode `010`) AND R0030's own already-real
  `MOVE.L Dn,(An)+` (mode `011`)
- determinism, and a dedicated "walks BACKWARD through memory" test
  writing four sequential values via the same address register - the
  write-side mirror of R0033's own backward-walk read test

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2428
across all twenty suites (582 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0034 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0034 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 32nd consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_write32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

No new correctness-critical property is introduced by this Release
(see `specs/accuracy_classification.md`) - the properties this Release
depends on (`read_address_register`'s/`write_address_register`'s own
A7 resolution, `am_memory_write32`'s bounds-check-before-write
ordering including the overflow branch) were each already hand-
verified during R0025's, R0026's, R0029's, and R0033's own Gate 4
work respectively. This Release's own Gate 4 work instead hand-traced
the COMBINATION on the write side: confirming
`handle_move_l_dn_pd`'s own source calls `am_memory_write32` with
`new_address` (the already-decremented local), never with
`read_address_register`'s own raw return value - the write-side
mirror of the specific risk R0033's own Gate 4 work identified and
verified on the read side.
