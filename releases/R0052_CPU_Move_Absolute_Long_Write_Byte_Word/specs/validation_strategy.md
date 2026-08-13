# Technical Specification — Validation Strategy
Release: R0052_CPU_Move_Absolute_Long_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 42 new tests, 82
new checks, 1793 total checks in this suite), 21 tests x 2 sizes,
covering:

- basic effective-address store at byte/word size, with a neighboring
  byte/word confirmed left untouched
- source register left unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`)
- TWO distinct failure-point tests per size: address-word read
  failing, effective-address write failing (both `cpu` AND `memory`
  confirmed unmodified)
- misdecode regression against SEVEN prior byte/word-write sibling
  rows per size: R0028 (plain indirect), R0032 (postincrement), R0036
  (predecrement), R0040 (displacement), R0044 (indexed), and R0048
  (Absolute Short byte/word write) — the project's first seven-sibling
  non-collision proof on the WRITE side
- determinism, and a repeated-N-times test confirming `pc` advances by
  `6*N`

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3639
across all twenty suites (1793 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0052 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0052 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 47th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_write8`/`write16`
unchanged, both already existing since R0028.

## The property requiring hand-verification beyond automated testing

Re-confirmed, rather than assumed, that this specific direction/width
combination introduces no new machinery — checked the actual facts
(am_memory_write8/write16 already exist; no A7 exception applies)
rather than pattern-matching R0048's own "no new mechanism"
conclusion, reached for Absolute SHORT, a DIFFERENT mechanism. All 42
new tests passed on the first full build/test run, with zero
interaction-effect bugs.
