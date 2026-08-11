# Technical Specification — Validation Strategy
Release: R0036_CPU_Move_Predecrement_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 76 new checks, 730
total in this suite), 18 tests per size (36 total):

- basic store-and-decrement correctness at each size, using a NON-A7
  register to establish the baseline (unexceptional) decrement amount
  explicitly, and a poison value at the original address confirming
  decrement-before-access on the write side
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- source register proven unchanged at each size
- full register isolation (`poison_registers`), confirming the
  destination address register's own post-decrement value and the
  written memory content at each size
- **the A7 byte-size exception, reapplied on write-back**: both
  user-mode and supervisor-mode byte-size predecrement of A7 assert
  the exact `-2` decrement when used as MOVE's destination; word-size
  A7 predecrement is confirmed to be the SAME `-2` any other register
  gets at that width
- a failed Memory write exercising the overflow-aware bounds-check
  branch (mirroring R0033/R0034/R0035's own failure test shape),
  confirmed via full `memcmp` on both `cpu` and `memory` to leave both
  completely unmodified, at each size
- misdecode regression at each size against THREE shapes: a
  MOVEA-shaped/reserved opcode, and dual non-collision proofs against
  BOTH R0028's own already-real `MOVE.B/W Dn,(An)` AND R0032's own
  already-real `MOVE.B/W Dn,(An)+`
- determinism, and a dedicated "walks BACKWARD through memory" test at
  each size

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff,
alongside `include/aminds/am_cpu.h`, `src/machine/am_cpu.c`, and
`CMakeLists.txt` (documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 2576
across all twenty suites (730 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0036 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0036 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 34th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_write8`/`write16`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `handle_move_b_dn_pd`'s own
call to `predecrement_byte_amount` was confirmed, via direct source
inspection and `grep`, to reuse R0035's own helper UNCHANGED (no new
helper introduced, no divergence between the read-side and write-side
call), while simultaneously confirming NO cross-mechanism call to
`postincrement_byte_amount` was introduced anywhere in this Release's
own new code - the same mechanical verification discipline R0035
established, applied here to confirm correct reuse rather than correct
separation.
