# Technical Specification — Validation Strategy
Release: R0247_CPU_Shift_Rotate_Rol_Ror_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two **new files**, same dependency-free `[PASS]`/`[FAIL]` style as
every prior suite:

- `tests/machine/test_cpu_rol.c` — 18 checks across 10 tests: returns
  OK/`pc += 2`; the wrapped-bit proof (contrasted against ASL's own
  bit-loss); the "field 0 means 8" convention; **X unchanged when C
  is set** AND **X unchanged when C is clear** (two-sided pair); V
  always clear; register-field isolation; system-byte isolation; a
  double non-collision regression (against ROR's own real opcode AND
  against ASL's own real opcode); determinism.
- `tests/machine/test_cpu_ror.c` — 18 checks across 10 tests: mirrors
  ROL's own battery, substituting the bottom-to-top wrap proof
  (contrasted against ASR's own sign-extending bit-loss).

36 checks total across 20 tests. NULL/uninitialized-argument handling
not duplicated - already fully covered by `test_cpu_instruction_
cycle.c`.

## R0245's own lesson applied proactively, a third time: zero test-authoring bugs

Both MATCH constants were derived correctly as their own field=0 base
from the start, verified by direct arithmetic before any handler code
was written. All checks passed on the first build/test run for both
files.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every test address
was still chosen from a pre-planned, sequential range (`0x000-0x0B0`)
for consistency with every prior Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0247 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0247 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: two genuinely new build targets

`add_executable(test_cpu_rol ...)`, `test_cpu_ror` — two new
`add_test` entries, and new `verify` target wiring.
