# Technical Specification — Validation Strategy
Release: R0048_CPU_Move_Absolute_Short_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 42 new tests, 82
new checks, 1547 total checks in this suite), 21 tests x 2 sizes,
covering:

- basic effective-address store at byte/word size, with a neighboring
  byte/word confirmed left untouched (only the narrow value's own
  width is written)
- source register left unchanged
- sign-extension re-verified at both narrower sizes via directed
  failure
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`)
- TWO distinct failure-point tests per size: extension-word read
  failing, effective-address write failing (both `cpu` AND `memory`
  confirmed unmodified)
- misdecode regression against FIVE prior byte/word-write sibling rows
  per size: R0028 (plain indirect), R0032 (postincrement), R0036
  (predecrement), R0040 (displacement), R0044 (indexed) - the first
  five-sibling non-collision proof against this DIFFERENT sibling set
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3393
across all twenty suites (1547 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0048 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0048 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 43rd consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_write8`/`write16`
unchanged, both already existing since R0028.

## The property requiring hand-verification beyond automated testing

Re-confirmed, rather than assumed, that this specific direction/width
combination introduces no new machinery - checked the actual facts
(am_memory_write8 already exists; no A7 exception applies) rather than
pattern-matching R0040's/R0044's own "no new mechanism" conclusions,
each reached for a DIFFERENT mechanism, before writing any
implementation code.

All 42 new tests passed on the first full build/test run, with zero
interaction-effect bugs - confirming that composing R0046's own
address computation with the byte/word narrow-write idiom needed no
glue-code surprises, consistent with this project's own repeated
finding that genuinely orthogonal, independently-proven pieces compose
cleanly.
