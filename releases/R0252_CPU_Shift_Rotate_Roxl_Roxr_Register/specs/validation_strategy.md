# Technical Specification — Validation Strategy
Release: R0252_CPU_Shift_Rotate_Roxl_Roxr_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite:

- `tests/machine/test_cpu_roxl.c` — 22 new checks across 11 new tests:
  returns OK/`pc += 2`; the `orig_shift == 0` vs. `orig_shift == 33`
  EQUIVALENCE proven in both starting-X states (contrasted directly
  against ROL's own R0251 divergence); the `effective_shift == 32`
  boundary; old X rotating into a general bit position (not just
  bit 0/1, unlike the quick-count form's own single-position tests);
  the count register masked to 6 bits and then reduced modulo 33; the
  same-register (`ROXL.L D3,D3`) read-before-write proof;
  register-field isolation; V always clear; system-byte isolation; a
  triple non-collision regression; determinism.
- `tests/machine/test_cpu_roxr.c` — 23 new checks across 11 new tests:
  mirrors ROXL's own battery in the opposite rotation direction.

45 new checks total across 22 new tests. NULL/uninitialized-argument
handling not duplicated - already fully covered by
`test_cpu_instruction_cycle.c`.

## Result-value formulas independently verified before any test was written

A standalone 1152-case numeric cross-check extending R0248's own
quick-count verification (previously only `data` 1-8) to the full
`shift` range 1-32 this Release's own register-count form requires
(see `roxl_roxr_register_semantics.md`) - zero mismatches.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every new test
address was chosen from a fresh sequential range (`0x0E0-0x1D0`)
continuing directly from each file's own existing quick-count test
addresses, for consistency with every prior Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0252 test file OTHER than `test_cpu_roxl.c`/
`test_cpu_roxr.c` requires **zero source edits** — verified via
`git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0252 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_roxl`/`test_cpu_roxr` are extended in place, not forked —
only the `verify` target's own descriptive echo strings were updated
to mention both quick-count and register-count forms.

## MILESTONE: full-suite regression confirms the entire register-count Shift/Rotate family

The `verify` target's own full run, executed after this Release's own
changes, exercises all four register-count Releases (R0249-R0252)
together for the first time as a completed family, alongside the
already-complete quick-count family (R0245-R0248) - zero regressions
observed across either family.
