# Technical Specification — Validation Strategy
Release: R0059_CPU_Add_Address_Register_Indirect

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 20 new tests, 44
new checks, 183 total checks in this suite), covering:

- basic sum computation (Memory-sourced operand + Dn -> Dn)
- address register left unchanged (no side effect, plain indirect)
- full isolation (`poison_registers`), confirming every other D and A
  register is untouched
- N/Z boundaries
- a full four-quadrant V/C boundary matrix, reused from R0010's own
  ADD.L Dn,Dn test values, with the second operand now Memory-sourced
- X mirrors C, both set and clear starting states
- system byte unaffected
- A7-as-base in both user and supervisor mode
- ONE failure-point test (the source read failing)
- misdecode regression against ADD.L Dn,Dn's own real row (source mode
  000) and ADDA.L's own opmode-111 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `2*N`, with D0 accumulating from an unchanging Memory-sourced operand

## Regression validation

All nineteen other prior test files require **zero source edits** —
verified via `git status --short` showing no changes outside
`test_cpu_add.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates only). Notably, `test_cpu_move.c` is
UNCHANGED for the first time since R0008 — this is the first Release
in the project's history to extend a DIFFERENT test file than MOVE's
own.

Total checks freshly enumerated by direct per-suite execution: 4109
across all twenty suites (183 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0059 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0059 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 54th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read32` unchanged,
already existing since R0004.

## The property requiring hand-verification beyond automated testing

That `read_address_register`/`am_memory_read32` compose cleanly with a
DIFFERENT mnemonic's own CCR formula, at a genuinely new call site
(ADD's own source-address role, not MOVE's), was confirmed by direct
inspection of the resulting handler body before writing any tests —
the two pieces (address computation, CCR computation) never interact
except through the single fetched `uint32_t` value.

## One test-authoring bug caught and fixed during Gate 4 (not a
production bug)

`test_add_l_ai_targets_correct_registers_only`'s first draft omitted
setting `cpu.pc` before executing. Caught on first test run (1 check
failed) and fixed by adding the missing assignment.
