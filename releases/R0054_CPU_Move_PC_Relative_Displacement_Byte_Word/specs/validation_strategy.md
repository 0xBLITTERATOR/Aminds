# Technical Specification — Validation Strategy
Release: R0054_CPU_Move_PC_Relative_Displacement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 42 new tests, 84
new checks, 1920 total checks in this suite), 21 tests x 2 sizes,
covering:

- basic effective-address fetch at byte/word size, using a
  genuinely non-zero displacement from the first test onward
- destination's own stale upper bits preserved
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`)
- TWO distinct failure-point tests per size: extension-word read
  failing, effective-address read failing
- misdecode regression against SEVEN prior sibling rows per size:
  R0027 (plain indirect), R0031 (postincrement), R0035
  (predecrement), R0039 (displacement), R0043 (indexed), R0047
  (Absolute Short), and R0051 (Absolute Long) — the project's first
  eight-sibling non-collision proof against the byte/word-READ
  sibling set
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`, using a per-iteration recomputed displacement so all four
  instructions correctly reach the SAME shared target address despite
  `pc` itself changing each iteration

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3766
across all twenty suites (1920 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0054 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0054 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 49th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read8`/`read16`
unchanged, both already existing since R0027.

## The property requiring hand-verification beyond automated testing

Re-confirmed, rather than assumed, that PC-relative Displacement's own
first byte-sized Release introduces no new machinery — checked the
actual facts (am_memory_read8/read16 already exist; no A7 exception
applies since the base is the program counter) rather than pattern-
matching R0047's/R0051's own "no new mechanism" conclusions, reached
for DIFFERENT mechanisms, before writing any implementation code.

## Test-authoring self-check applied proactively

R0053's own newly-caught "zero-displacement overlap" lesson was
applied from the very first test written in this Release, rather than
re-discovered via failing tests. All 42 new tests passed on the first
full build/test run.
