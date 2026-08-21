# Technical Specification — Validation Strategy
Release: R0248_CPU_Shift_Rotate_Roxl_Roxr_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two **new files**, same dependency-free `[PASS]`/`[FAIL]` style as
every prior suite:

- `tests/machine/test_cpu_roxl.c` — 24 checks across 11 tests: returns
  OK/`pc += 2`; **old `X` rotates into the vacated bit** (same operand,
  `X` clear vs. set, two different results) AND a companion test
  confirming the same operand with `X` clear leaves the vacated bit
  clear; **`C` and new `X` set TOGETHER** in both directions (old `X`
  clear → new `C`/`X` set; old `X` set → new `C`/`X` clear); the
  "field 0 means 8" convention; V always clear; register-field
  isolation; system-byte isolation; a triple non-collision regression
  (against ROL's own, ROR's own, AND ROXR's own real opcodes);
  determinism.
- `tests/machine/test_cpu_roxr.c` — 24 checks across 11 tests: mirrors
  ROXL's own battery in the opposite rotation direction (old `X` rotates
  into bit 31 instead of bit 0; new `C`/`X` sourced from bit 0 instead
  of bit 31; non-collision regression against ROR's own, ROL's own, AND
  ROXL's own real opcodes).

48 checks total across 22 tests. NULL/uninitialized-argument handling
not duplicated - already fully covered by `test_cpu_instruction_
cycle.c`.

## R0245's own lesson applied proactively, a fourth time: zero test-authoring bugs

Both MATCH constants were derived correctly as their own field=0 base
from the start, verified by direct arithmetic before any handler code
was written. All checks passed on the first build/test run for both
files.

## Result-value formulas independently verified before any test was written

Since ROXL/ROXR's own "X as both input and output" mechanic has no
prior precedent in this codebase, the closed-form result-value
formulas were verified via a standalone 256-case numeric cross-check
against an iterative single-bit reference implementation (see
`roxl_roxr_semantics.md`) before `test_cpu_roxl.c`/`test_cpu_roxr.c`
were written — specifically de-risking the ROXR formula, the one
formula in this Release without a fully independent hand-verified
numeric trace during derivation.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every test address
was still chosen from a pre-planned, sequential range (`0x000-0x0D0`)
for consistency with every prior Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0248 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0248 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: two genuinely new build targets

`add_executable(test_cpu_roxl ...)`, `test_cpu_roxr` — two new
`add_test` entries, and new `verify` target wiring.
