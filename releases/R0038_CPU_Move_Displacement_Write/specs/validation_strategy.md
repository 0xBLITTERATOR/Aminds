# Technical Specification — Validation Strategy
Release: R0038_CPU_Move_Displacement_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 44 new checks, 814
total in this suite), 22 tests covering:

- basic effective-address store, distinct positive- and negative-
  displacement tests (the negative one proving sign-extension on the
  write side), and a zero-displacement test confirming it collapses to
  the same address plain indirect write (R0026) would use
- `pc` advancing by exactly 4
- source register AND base address register both left completely
  unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register/memory isolation (`poison_registers`)
- A7 aliasing in both user mode (`usp`) and supervisor mode (`ssp`)
- TWO distinct failure-point tests: the extension-word read failing,
  and the extension word succeeding but the effective-address WRITE
  failing — each confirmed via full `memcmp` on both `cpu` and
  `memory` to leave both completely unmodified
- misdecode regression against FOUR shapes: a still-unimplemented
  MOVEA-shaped destination-mode-001 opcode, and THREE non-collision
  proofs against R0026's plain indirect, R0030's postincrement, and
  R0034's predecrement `.L` write rows — the second three-sibling
  check in this project
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N` and that four repetitions writing to the SAME address (An
  never changes) leave only the LAST write's own value behind

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates) show a diff.

Total checks freshly enumerated by direct per-suite execution: 2660
across all twenty suites (814 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0038 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0038 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 36th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read16`/`write32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The dest-mode step-size arithmetic (`0x40` per unit, not `0x8`) was
hand-traced against all three already-real destination-mode values
(010→0x2080, 011→0x20C0, 100→0x2100) confirming a constant `+0x40`
step between each, before applying the same step once more to reach
mode 101's own `0x2140` - a direct numeric sanity check independent of
both the bit-level derivation and the Musashi cross-check, the same
"three independent confirmations" rigor R0037's own encoding received.
