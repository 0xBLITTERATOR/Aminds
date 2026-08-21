# Technical Specification — Validation Strategy
Release: R0244_CPU_Bit_Manipulation_Immediate

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Four **extended-in-place** files, same dependency-free `[PASS]`/
`[FAIL]` style as every prior suite, 16 new checks each (64 total):

- `tests/machine/test_cpu_btst.c` (32 total) — return/`pc += 4`; Z
  set/cleared from the tested bit's own pre-modification value; the
  modulo-32 wrap; N/V/C unaffected AND the destination is never
  modified (BTST-specific); the extension-word read-failure behavior
  (the genuinely new failure class); register-field isolation; a
  non-collision regression against the register form; determinism.
- `tests/machine/test_cpu_bchg.c` (31 total) — mirrors BTST's own
  battery, substituting "complements the tested bit" for BTST's own
  "never modifies".
- `tests/machine/test_cpu_bclr.c` (31 total) — substituting "clears
  the tested bit".
- `tests/machine/test_cpu_bset.c` (31 total) — substituting "sets the
  tested bit".

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Address planning: pre-planned, not discovered reactively

Every test address was chosen from a pre-planned, sequential range
(`0x0A0-0x110`) BEFORE any test was written, across all four files.
All checks passed on the first build/test run.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own four new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0244 test file EXCEPT the four Bit Manipulation files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0244 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt` (unchanged — no new
build target, unlike R0243's own four new executables).
