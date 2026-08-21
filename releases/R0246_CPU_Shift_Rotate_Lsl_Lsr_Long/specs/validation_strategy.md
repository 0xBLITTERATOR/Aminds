# Technical Specification — Validation Strategy
Release: R0246_CPU_Shift_Rotate_Lsl_Lsr_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two **new files**, same dependency-free `[PASS]`/`[FAIL]` style as
every prior suite:

- `tests/machine/test_cpu_lsl.c` — 19 checks across 10 tests: returns
  OK/`pc += 2`; basic shift; the "field 0 means 8" convention;
  register-field isolation; N/Z boundaries; **V always clear even for
  the exact operand that sets V for ASL**; system-byte isolation; a
  double non-collision regression (against LSR's own real opcode AND
  against ASL's own real opcode); determinism.
- `tests/machine/test_cpu_lsr.c` — 20 checks across 11 tests: mirrors
  LSL's own battery, substituting the zero-fill proof (contrasted
  against ASR's own sign-extension) and the always-clear-V/N proofs.

39 checks total across 21 tests. NULL/uninitialized-argument handling
not duplicated - already fully covered by `test_cpu_instruction_
cycle.c`.

## R0245's own lesson applied proactively: zero test-authoring bugs

The MATCH-constant field-baking bug R0245 caught reactively (see that
Release's own `specs/asl_asr_semantics.md`) was avoided here by
deriving both MATCH constants correctly as their own field=0 base
from the start, verified by direct arithmetic before any handler code
was written. All checks passed on the first build/test run for both
files.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every test address
was still chosen from a pre-planned, sequential range (`0x000-0x0C0`)
for consistency with every prior Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0246 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0246 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: two genuinely new build targets

`add_executable(test_cpu_lsl ...)`, `test_cpu_lsr` — two new
`add_test` entries, and new `verify` target wiring.
