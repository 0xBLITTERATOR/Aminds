# Technical Specification — Validation Strategy
Release: R0241_CPU_Lea

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_lea.c` — a **new file**, 45 checks across 27
tests, same dependency-free `[PASS]`/`[FAIL]` style as every prior
suite. Per submode:

- **AI**: returns OK, `pc += 2` (no extension word at all); loads the
  source address into the destination; leaves the source unchanged;
  the CCR-untouched proof (entire SR poisoned, confirmed unchanged);
  register-field isolation (`poison_registers`); A7 as source (usp,
  user mode) and A7 as destination (ssp, supervisor mode); determinism.
- **DI**: returns OK, `pc += 4`; negative-displacement sign-extension
  proof; extension-word read-failure behavior; non-collision
  regression against AI.
- **IX**: returns OK, `pc += 4`; address-register-as-index proof;
  non-collision regression against DI.
- **AW**: returns OK, `pc += 4`; correct absolute-short address;
  non-collision regressions against AL and IX.
- **AL**: returns OK, `pc += 6` (a new value); correct absolute-long
  address; address-word read-failure behavior.
- **PCDI**: returns OK, `pc += 4`; the PC-relative-base proof (base is
  the extension word's own address, not the opcode's); non-collision
  regression against AL.
- **PCIX**: returns OK, `pc += 4`; the PC-relative-base proof combined
  with the brief-extension-word index decode; determinism.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Address planning: pre-planned, not discovered reactively

Every test address was chosen from a pre-planned, sequential range
(`0x000-0x1B0`) BEFORE any test was written. All checks passed on the
first build/test run.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for LEA's own seven new opcode
values and the `0100`-prefixed opcode space generally BEFORE writing
any code. Found zero existing constants or handlers in this range.

## Regression validation

Every pre-R0241 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0241 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: a genuinely new build target

Unlike every ADDQ/SUBQ Release since R0225 (which extended existing
executables), R0241 adds a new `add_executable(test_cpu_lea ...)`
target, a new `add_test`, and new `verify` target wiring - the first
new test executable added since `test_cpu_subq` at R0227.
