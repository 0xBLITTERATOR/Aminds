# Technical Specification — Validation Strategy
Release: R0009_CPU_Move_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended, 65 new checks, 339 total
across all suites) — same dependency-free `[PASS]`/`[FAIL]` style,
per size (`.B`/`.W`):

- basic copy, PC advance, source unchanged;
- source's stale upper bits don't leak into the copied value;
- **destination's upper bits preserved exactly** — the defining new
  correctness property (poison the destination's upper 24/16 bits,
  verify byte-for-byte survival);
- N/Z at boundaries, **reflecting the narrow slice, not the full
  32-bit register** (two-sided proof in both directions);
- V/C unconditionally cleared; X unaffected both directions; system
  byte unaffected;
- register-field-extraction correctness at both endpoints;
- full register-targeting isolation;
- same-register source/destination legal no-op;
- the size-specific adjacency regression (`.B`'s reserved/illegal
  pattern, `.W`'s legitimate MOVEA.W), both via
  `AM_ERROR_OPCODE_NOT_IMPLEMENTED` with full pre/post `memcmp`;
- determinism; repeatability.

Plus one cross-size test (`test_move_size_field_discriminates_b_w_l`):
a single seeded register, dispatched once via each of `.B`/`.W`/`.L`'s
real opcodes, confirming each reaches its own handler and only its own
width changes — protects against the three now-coexisting
`0xF1F8`-shaped masks ever being confused.

NULL/uninitialized-argument handling not duplicated — already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

The six pre-R0008 test files (`test_cpu_instruction_cycle.c`,
`test_cpu_moveq.c`, `test_cpu_clr.c`, `test_cpu_not.c`,
`test_cpu_swap.c`, `test_cpu_ext.c`) require **zero source edits**;
all six suites' existing checks continue to pass unmodified — verified
via `git diff --stat` showing no changes.

`test_cpu_move.c` itself shows a diff — this is **expected and
correct**, not a regression-discipline violation (see the parent
Release Document, Section 9): R0008's own 29 checks remain textually
present, unmodified in logic, and passing; the diff consists only of
the generalized `move_opcode()` helper, a header comment update, and
`main()`'s call list, verified by inspection of the diff (no deletions
of R0008 assertion logic).

`test_machine_skeleton` and `test_cpu_reset` also continue to pass
unmodified.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0009 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 7th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files.
