# Technical Specification — Validation Strategy
Release: R0242_CPU_Pea

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_pea.c` — a **new file**, 42 checks across 25
tests, same dependency-free `[PASS]`/`[FAIL]` style as every prior
suite. Per submode:

- **AI**: returns OK, `pc += 2`; pushes the source address and
  decrements A7 by 4; leaves the source unchanged; the CCR-untouched
  proof; `PEA (A7)` correctness (source read independent of the
  destination's own decrement) in supervisor mode; determinism.
- **DI**: returns OK, `pc += 4`; correct displaced address pushed;
  extension-word read-failure behavior; **the push-failure behavior**
  (a genuinely new failure class, out-of-range new stack address);
  non-collision regression against AI.
- **IX**: returns OK, `pc += 4`; address-register-as-index proof;
  non-collision regression against DI.
- **AW**: returns OK, `pc += 4`; correct absolute-short address
  pushed; non-collision regressions against AL and IX.
- **AL**: returns OK, `pc += 6`; correct absolute-long address pushed;
  address-word read-failure behavior.
- **PCDI**: returns OK, `pc += 4`; the PC-relative-base proof;
  non-collision regression against AL.
- **PCIX**: returns OK, `pc += 4`; the PC-relative-base proof combined
  with the brief-extension-word index decode; determinism.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Address planning: stack pointer kept in its own separate range

Every opcode/extension-word address was chosen from a pre-planned,
sequential range (`0x000-0x190`), with the stack pointer itself
(`usp`) deliberately kept in a distinct range (`0x300`, decrementing
downward) BEFORE any test was written — continuing R0234's own lesson,
extended here to PEA's own destination-write shape. All checks passed
on the first build/test run.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for PEA's own seven new opcode
values BEFORE writing any code. Found zero existing constants or
handlers in this range.

## Regression validation

Every pre-R0242 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0242 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: a genuinely new build target

A new `add_executable(test_cpu_pea ...)` target, a new `add_test`, and
new `verify` target wiring — the second new test executable added this
segment, following R0241's own `test_cpu_lea`.
