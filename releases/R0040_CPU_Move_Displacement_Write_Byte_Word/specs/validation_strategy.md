# Technical Specification — Validation Strategy
Release: R0040_CPU_Move_Displacement_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 88 new checks, 982
total in this suite), 24 tests per size (48 total):

- basic effective-address store, distinct positive- and negative-
  displacement tests, and a zero-displacement test confirming it
  collapses to plain indirect's own write address (R0028)
- `pc` advancing by exactly 4 at both sizes
- source register AND base address register both left completely
  unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register/memory isolation (`poison_registers`)
- A7 aliasing in both user mode and supervisor mode
- TWO distinct failure-point tests per size: extension-word read
  failing, and the extension word succeeding but the effective-address
  WRITE failing — each confirmed via full `memcmp` on both `cpu` and
  `memory`
- misdecode regression against FOUR shapes per size: a still-
  unimplemented/MOVEA-shaped opcode, and THREE non-collision proofs
  against R0028's plain indirect, R0032's postincrement, and R0036's
  predecrement byte/word write rows — the fifth and sixth three-
  sibling checks in this project
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N` and that four repetitions writing to the SAME address leave
  only the LAST write's own value behind, at each size

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates) show a diff.

Total checks freshly enumerated by direct per-suite execution: 2828
across all twenty suites (982 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0040 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0040 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 38th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_write8`/`write16`
unchanged, no new Memory primitive needed.
