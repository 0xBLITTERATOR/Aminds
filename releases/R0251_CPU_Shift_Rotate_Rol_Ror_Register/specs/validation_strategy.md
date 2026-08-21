# Technical Specification — Validation Strategy
Release: R0251_CPU_Shift_Rotate_Rol_Ror_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite:

- `tests/machine/test_cpu_rol.c` — 25 new checks across 11 new tests:
  returns OK/`pc += 2`; the `orig_shift == 0` vs. `orig_shift == 32`
  divergence proven with the IDENTICAL destination value in both cases
  (same value, different C outcome); a basic nonzero-count rotation;
  the count register masked to 6 bits AND THEN reduced modulo 32 in
  one combined test (count register value 100); the two-sided
  X-never-touched proof; V always clear; the same-register
  (`ROL.L D3,D3`) read-before-write proof; register-field isolation;
  system-byte isolation; a double non-collision regression;
  determinism.
- `tests/machine/test_cpu_ror.c` — 25 new checks across 11 new tests:
  mirrors ROL's own battery, substituting bit 31 (not bit 0, unlike
  ROL) as the single-bit `C` source at `effective_shift == 0`.

50 new checks total across 22 new tests. NULL/uninitialized-argument
handling not duplicated - already fully covered by
`test_cpu_instruction_cycle.c`.

## Result-value and C formulas independently verified before any test was written

A standalone 1152-case numeric cross-check against a reference
implementation that performs the rotation the LONG way (one bit at a
time, `orig_shift` times, without pre-reducing modulo 32) - this
positively confirms the periodicity assumption the closed-form formula
depends on, rather than merely assuming it (see
`rol_ror_register_semantics.md`). Zero mismatches.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every new test
address was chosen from a fresh sequential range (`0x0C0-0x190`)
continuing directly from each file's own existing quick-count test
addresses, for consistency with every prior Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0251 test file OTHER than `test_cpu_rol.c`/`test_cpu_ror.c`
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0251 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_rol`/`test_cpu_ror` are extended in place, not forked — only
the `verify` target's own descriptive echo strings were updated to
mention both quick-count and register-count forms.
