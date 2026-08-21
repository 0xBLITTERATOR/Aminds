# Technical Specification — Validation Strategy
Release: R0245_CPU_Shift_Rotate_Asl_Asr_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two **new files**, same dependency-free `[PASS]`/`[FAIL]` style as
every prior suite:

- `tests/machine/test_cpu_asl.c` — 21 checks across 11 tests: returns
  OK/`pc += 2`; basic shift computation; the "field 0 means 8"
  convention; register-field isolation; N set for a negative result;
  Z set for an exact-zero result; **V and C both set together**
  (unlike ADDQ); V clear when the sign is stable throughout the shift;
  system-byte isolation; a non-collision regression against ASR's own
  real opcode; determinism.
- `tests/machine/test_cpu_asr.c` — 18 checks across 11 tests: mirrors
  ASL's own battery, substituting sign-extension proof and
  always-clear-V proof for ASL's own overflow tests.

39 checks total across 22 tests. NULL/uninitialized-argument handling
not duplicated - already fully covered by `test_cpu_instruction_
cycle.c`.

## A genuine bug caught by the first test run, fixed before any documentation was written

The MATCH-constant field-baking bug (see `specs/asl_asr_semantics.md`
for the full account) was caught immediately: every single test in
`test_cpu_asl`'s own first run failed, starting with the most basic
`returns AM_OK` check. Diagnosed via a standalone scratch C
reproduction (`debug_asl.c`, isolated to the dispatch lookup, deleted
after the fix was confirmed) that printed the constructed opcode, the
MASK/MATCH values, and the returned status - confirming the opcode
never matched any table row rather than matching the wrong one. Fixed
by re-deriving both MATCH constants as their own field=0 base values.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every test address
was still chosen from a pre-planned, sequential range (`0x000-0x0B0`)
for consistency with every prior Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0245 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0245 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: two genuinely new build targets

`add_executable(test_cpu_asl ...)`, `test_cpu_asr` — two new
`add_test` entries, and new `verify` target wiring.
