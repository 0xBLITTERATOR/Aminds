# Technical Specification — Validation Strategy
Release: R0042_CPU_Move_Indexed_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 55 new checks,
1089 total in this suite), 31 tests covering:

- basic effective-address store with the three-term sum
- dual index-size contrast pairs on the write side: data-register
  index at W size (succeeds) directly contrasted against the SAME
  register at L size (deliberately fails, out of range), repeated for
  an address-register index
- 8-bit displacement sign-extension, positive and negative, on
  write-back
- a zero-index/zero-displacement test confirming collapse to plain
  indirect's own write address (R0026)
- source register, base register, AND index register all left
  completely unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register/memory isolation (`poison_registers`)
- A7 aliasing at FOUR call sites: base/user, base/supervisor,
  index/user, index/supervisor
- TWO distinct failure-point tests: extension-word read failing, and
  the extension word succeeding but the effective-address WRITE
  failing — each confirmed via full `memcmp` on both `cpu` and
  `memory`
- misdecode regression against FIVE shapes: a still-unimplemented
  MOVEA-shaped opcode, and FOUR non-collision proofs against R0026's
  plain indirect, R0030's postincrement, R0034's predecrement, and
  R0038's displacement `.L` write rows — the write-direction mirror of
  R0041's own four-sibling read-direction proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates) show a diff.

Total checks freshly enumerated by direct per-suite execution: 2935
across all twenty suites (1089 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0042 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0042 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 40th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read16`/`write32`
unchanged, no new Memory primitive needed.
