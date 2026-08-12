# Technical Specification — Validation Strategy
Release: R0047_CPU_Move_Absolute_Short_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 42 new tests, 80
new checks, 1465 total checks in this suite), 21 tests x 2 sizes,
covering:

- basic effective-address fetch at byte/word size
- destination's own stale upper bits preserved (24 bits for byte, 16
  for word)
- sign-extension re-verified at both narrower sizes via directed
  failure
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`)
- TWO distinct failure-point tests per size: extension-word read
  failing, effective-address read failing
- misdecode regression against FIVE prior byte/word-read sibling rows
  per size: R0027 (plain indirect), R0031 (postincrement), R0035
  (predecrement), R0039 (displacement), R0043 (indexed) - the first
  five-sibling non-collision proof against this DIFFERENT sibling set
  (distinct from R0045's own `.L`-read set)
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3311
across all twenty suites (1465 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0047 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0047 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 42nd consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read8`/`read16`
unchanged, both already existing since R0027.

## The property requiring hand-verification beyond automated testing

Re-confirmed, rather than assumed, that Absolute Short's own first
byte-sized Release introduces no new machinery - checked the actual
facts (am_memory_read8 already exists; no A7 exception applies since
there's no register at all) rather than pattern-matching R0039's/
R0043's own "no new mechanism" conclusions, each reached for a
DIFFERENT mechanism, before writing any implementation code.

## Test-authoring self-check applied

One arithmetic slip caught and fixed during Gate 4 (not a production
bug): the byte-size `targets_correct_registers_only` test initially
asserted the wrong poisoned-upper-bits value for D5 (`0xDEAD0500`
instead of the correct `0xDEAD0000`, from masking the poison pattern
`0xDEAD0005` with `0xFFFFFF00`) - caught on first test run and
corrected.
