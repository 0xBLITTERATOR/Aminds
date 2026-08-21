# Technical Specification — Validation Strategy
Release: R0243_CPU_Bit_Manipulation_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Four **new files**, same dependency-free `[PASS]`/`[FAIL]` style as
every prior suite:

- `tests/machine/test_cpu_btst.c` — 16 checks: returns OK/`pc += 2`;
  Z set when the tested bit is zero; Z cleared when it is one; the
  modulo-32 wrap proof; N/V/C unaffected AND the destination is never
  modified (BTST-specific); the bit-number source register unchanged;
  register-field isolation; the same-register-source-and-destination
  case; determinism.
- `tests/machine/test_cpu_bchg.c` — 15 checks: returns OK/`pc += 2`;
  complements a zero bit to one (with the correct Z); complements a
  one bit to zero (with the correct Z); the modulo-32 wrap proof;
  N/V/C unaffected; the source register unchanged; register-field
  isolation; the same-register case; determinism.
- `tests/machine/test_cpu_bclr.c` — 15 checks: mirrors BCHG's own
  battery, substituting "clears a set bit" / "leaves an already-clear
  bit clear" for BCHG's own complement pair.
- `tests/machine/test_cpu_bset.c` — 15 checks: mirrors BCHG's own
  battery, substituting "sets a clear bit" / "leaves an already-set
  bit set".

61 checks total across 36 tests. NULL/uninitialized-argument handling
not duplicated - already fully covered by
`test_cpu_instruction_cycle.c`.

## Address planning: pre-planned, not discovered reactively

Every test address was chosen from a pre-planned, sequential range
(`0x000-0x090`) BEFORE any test was written, across all four files.
All checks passed on the first build/test run.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own four new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0243 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0243 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: four genuinely new build targets

`add_executable(test_cpu_btst ...)`, `test_cpu_bchg`, `test_cpu_bclr`,
`test_cpu_bset` — four new `add_test` entries, and new `verify` target
wiring. The largest single-Release addition of new build targets since
R0016 (AND.L + OR.L) added two.
