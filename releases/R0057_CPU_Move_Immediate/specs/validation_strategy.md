# Technical Specification — Validation Strategy
Release: R0057_CPU_Move_Immediate

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 22 new tests, 43
new checks, 2130 total checks in this suite), covering:

- basic direct value fetch (no effective address at all)
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`), confirming EVERY A and D
  register (other than the destination) is untouched, including all
  seven A registers — this addressing mode has no register operand of
  any role whatsoever
- ONE failure-point test only (the immediate read itself failing) —
  the "effective address read failure" category does not apply, a
  genuinely new test-suite shape
- misdecode regression against NINE prior sibling rows: R0025 (plain
  indirect), R0029 (postincrement), R0033 (predecrement), R0037
  (displacement), R0041 (indexed), R0045 (Absolute Short), R0049
  (Absolute Long), R0053 (PC-relative Displacement), and R0055
  (PC-relative Indexed) — the project's largest and final
  non-collision proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `6*N`, with each of the four instructions reading its own
  independent immediate value (no shared-target arithmetic needed at
  all, unlike every prior addressing mode's own repeated-N-times test)

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3976
across all twenty suites (2130 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0057 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0057 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 52nd consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32` unchanged,
already existing since R0004.

## The property requiring hand-verification beyond automated testing

That immediate operands are fetched WITHOUT any effective-address
computation was verified by reading Musashi's own `OPER_I_32()` macro
and `m68ki_read_imm_32()` implementation directly, confirming neither
calls any `m68ki_get_ea_*` function at all — the first mechanism in
this project's own history to be grounded in a direct-read primitive
rather than an effective-address-computation one.

## Test-authoring bug caught and fixed during Gate 4 (not a production
bug)

The `does_not_misdecode_pcix_shape` misdecode-regression test's first
draft used a zero index and zero displacement for R0055's own sibling
opcode, causing the effective-address read (at `pc+2`) to self-overlap
the extension-word read at the exact same address — the same
zero-offset-overlap pattern R0053's own Precedent Library lesson
already warns about, momentarily forgotten while writing a MISDECODE
test rather than one of Immediate's own dedicated tests. Caught on
first test run (1 check failed) and fixed by using a genuinely
non-zero displacement so the two reads land at distinct addresses.
