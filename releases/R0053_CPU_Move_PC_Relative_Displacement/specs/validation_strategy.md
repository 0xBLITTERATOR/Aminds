# Technical Specification — Validation Strategy
Release: R0053_CPU_Move_PC_Relative_Displacement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 23 new tests, 43
new checks, 1836 total checks in this suite), covering:

- basic effective-address fetch relative to `pc+2`
- a dedicated test proving the base is EXACTLY `pc+2` (not `pc`, not
  `pc+4`), exploiting the natural overlap between the extension-word
  read and the effective-address read at zero displacement
- positive and negative displacement, each landing on a genuinely
  distinct, non-overlapping target address
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full isolation (`poison_registers`), confirming every A and D
  register (other than the destination) is untouched
- TWO distinct failure-point tests: the extension-word read failing,
  and the extension word succeeding but the effective-address read
  failing
- misdecode regression against SEVEN prior sibling rows: R0025 (plain
  indirect), R0029 (postincrement), R0033 (predecrement), R0037
  (displacement), R0041 (indexed), R0045 (Absolute Short), and R0049
  (Absolute Long) — the project's first eight-sibling non-collision
  proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`, using a per-iteration displacement so all four instructions
  correctly reach the SAME shared target address despite `pc` itself
  changing each iteration

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only).

Total checks freshly enumerated by direct per-suite execution: 3682
across all twenty suites (1836 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0053 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0053 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 48th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read16`/`read32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The exact PC-relative base value (`cpu->pc + 2`) was verified by
reading Musashi's own `m68ki_get_ea_pcdi` implementation directly
before any code was written, confirming `REG_PC` is captured before
the extension-word read advances it.

## Test-authoring bugs caught and fixed during Gate 4 (not production
bugs)

Several initial test setups placed a target value directly at the
same address as the extension word (displacement=0), which corrupted
the displacement itself since the target's own top 16 bits are read
as the displacement value. Caught on first test run (4 checks failed)
and fixed by either choosing target values whose own top 16 bits are
already `0x0000`, or by using a genuinely non-zero displacement so the
target lands at a distinct, non-overlapping address. The
`repeated_n_times_is_reproducible` test additionally required a
per-iteration displacement (rather than a fixed value) to correctly
reach the SAME shared target address across all four iterations, since
`pc` itself changes each iteration for a PC-relative computation.
