# Technical Specification — Validation Strategy
Release: R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 40 new tests, 87
new checks, 404 total checks in this suite), 20 tests x 2 sizes,
covering:

- basic sum WRITTEN TO MEMORY (a dedicated test proving the OLD
  Memory value is read and added, not overwritten)
- source register (Dn) left completely unchanged
- address register left unchanged
- full isolation, confirming Memory's own read-back value is correct
- N/Z boundaries, a full four-quadrant V/C boundary matrix per size
  (operand roles swapped from R0061's own), X mirrors C
- system byte unaffected
- A7-as-destination-address in both privilege modes
- ONE failure-point test per size (the destination read failing) plus
  the same "successful read implies successful write" behavior R0060
  already documented
- misdecode regression against ADD.B/W (An),Dn (R0061), ADD.L Dn,(An)
  (R0060, byte only), and ADDA.W's own opmode-011 shape (word only)
- determinism, and a repeated-N-times test confirming `pc` advances by
  `2*N`, with Memory itself accumulating across iterations

## Regression validation

All other prior test files require **zero source edits** — verified
via `git status --short` showing no changes outside `test_cpu_add.c`,
`am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`. `test_cpu_move.c` remains
unmodified (the fourth consecutive Release to leave it untouched).

Total checks freshly enumerated by direct per-suite execution: 4330
across all twenty suites (404 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0062 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0062 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 57th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read8`/`write8`/
`read16`/`write16` unchanged, all already existing since R0028.

## The property requiring hand-verification beyond automated testing

That ADD's own write direction remains a genuine read-modify-write at
byte and word widths (not a wider operation masked down) was verified
by reading Musashi's own `M68KMAKE_OP(add, 8, re, .)` / `add, 16, re,
.` C implementations directly before writing any code.

## No test-authoring bugs this time

All 40 new tests passed on the first full build/test run.
