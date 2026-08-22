# Technical Specification — Validation Strategy
Release: R0283_CPU_Move_Usp

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_move_usp.c` — new file, 22 tests

- **`MOVE An,USP` (4 tests)**: basic register-to-register correctness
  with `pc += 2`; `reg==7` (A7) correctly resolves to `ssp`; Privilege
  Violation raised correctly when Supervisor is clear, with `usp` left
  completely untouched and the pushed pc equal to the instruction's
  own unadvanced address; determinism.
- **`MOVE USP,An` (4 tests)**: the same structure, direction reversed
  (An left untouched on violation instead of `usp`).
- **Round trip (1 test)**: `MOVE An,USP` then `MOVE USP,An` (different
  register on each side) confirms the value survives the round trip
  through `usp` exactly.

9 named test functions, 22 individual `CHECK` assertions total.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for the `0x4E60`-`0x4E6F`
range before writing any test code: zero collisions. Brand-new
opcodes with no pre-existing callers.

## Address planning

New Move USP tests reuse the `0x100`-range for opcode placement
(matching the established convention across the exception/privilege
test files) and `0x300`/vector-8-at-`32`/handler-target-`0x400` for
the Privilege Violation tests, identical to R0281's/R0282's own
convention.

## Regression validation

Every pre-R0283 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0283 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_move_usp` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists.
