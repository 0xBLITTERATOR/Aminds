# Technical Specification — Validation Strategy
Release: R0058_CPU_Move_Immediate_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 47 new tests, 89
new checks, 2219 total checks in this suite), covering:

- basic direct value fetch (no effective address at all), at each
  size
- a DEDICATED test for the byte form proving the value is read as a
  full 16-bit word and masked to the low byte (a high byte of `0xFF`
  in the extension word must be discarded)
- destination's own stale upper bits preserved
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`), confirming EVERY A and D
  register (other than the destination) is untouched
- ONE failure-point test only per size (the immediate read itself
  failing)
- misdecode regression against NINE prior sibling rows per size:
  R0027 (plain indirect), R0031 (postincrement), R0035
  (predecrement), R0039 (displacement), R0043 (indexed), R0047
  (Absolute Short), R0051 (Absolute Long), R0054 (PC-relative
  Displacement), and R0056 (PC-relative Indexed) — the project's
  FINAL non-collision proof for MOVE's own addressing-mode surface
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`, with each instruction reading its own independent immediate
  value

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 4065
across all twenty suites (2219 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0058 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0058 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 53rd consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read16` unchanged,
already existing since R0004.

## The property requiring hand-verification beyond automated testing

That a byte-sized immediate must be read via `am_memory_read16` (not
`am_memory_read8`) and masked to its own low byte was re-verified
fresh against Musashi's own `m68ki_read_imm_8` implementation before
writing any code, rather than assumed to still be accurate from
R0057's own byproduct citation.

## No test-authoring bugs this time

All 47 new tests passed on the first full build/test run, zero
fix-up needed — the zero-offset-overlap self-check (applicable to any
test touching a PC-relative-family sibling opcode, per R0057's own
newly-caught lesson) was applied proactively from the start in the
`does_not_misdecode_pcix_shape` tests at both sizes.
