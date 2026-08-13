# Technical Specification — Validation Strategy
Release: R0060_CPU_Add_Address_Register_Indirect_Write

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 24 new tests, 50
new checks, 233 total checks in this suite), covering:

- basic sum WRITTEN TO MEMORY (not to a register) — a dedicated test
  proving the OLD Memory value is read and added, not overwritten
- source register (Dn) left completely unchanged — pure source, never
  the result
- address register left unchanged (no side effect)
- full isolation, confirming every D and A register, and Memory's own
  read-back value, all behave correctly
- N/Z boundaries; a full four-quadrant V/C boundary matrix (reused
  values from R0010/R0059, roles swapped); X mirrors C
- system byte unaffected
- A7-as-destination-address in both user and supervisor mode
- TWO failure-point tests: the destination READ failing, and a
  documented confirmation that in this project's own Memory model a
  successful read guarantees a successful write at the same address
  (no genuinely separate write-only failure exists here)
- misdecode regression against ADD.L (An),Dn (R0059, opmode 010),
  ADD.L Dn,Dn (R0010, opmode 010/ea-mode 000), ADDA.L's own opmode-111
  shape, and — notably — MOVE.L Dn,(An)'s own real opcode, confirming
  it still performs a PLAIN overwrite (not a read-modify-write),
  living at a completely different top nibble
- determinism, and a repeated-N-times test confirming `pc` advances by
  `2*N`, with Memory itself accumulating across iterations

## Regression validation

All other prior test files require **zero source edits** — verified
via `git status --short` showing no changes outside `test_cpu_add.c`,
`am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`. `test_cpu_move.c` remains
unmodified (the second consecutive Release to leave it untouched).

Total checks freshly enumerated by direct per-suite execution: 4159
across all twenty suites (233 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0060 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0060 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 55th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32`/
`am_memory_write32` unchanged, both already existing since R0004.

## The property requiring hand-verification beyond automated testing

That ADD's own write direction is a read-modify-write, not a plain
overwrite, was verified by reading Musashi's own
`M68KMAKE_OP(add, 32, re, .)` C implementation directly before writing
any code — the opcode table alone cannot answer this semantic
question.

## No test-authoring bugs this time

All 24 new tests passed on the first full build/test run.
