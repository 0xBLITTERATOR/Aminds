# Technical Specification — Validation Strategy
Release: R0286_CPU_Move_Sr_Destination

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_move_sr.c` — extended in place, 13 new tests

Following the CLR/NOT/MOVEA/MOVE-CCR/MOVE-SR-established convention
of a full battery on the richest destination form (AI) with lighter
representative coverage elsewhere:

- **AI (full battery, 6 tests)**: basic write-and-verify (the full
  `sr` word, including system-byte bits, lands correctly), a direct
  contrast test confirming the instruction executes normally with
  Supervisor clear (does NOT raise Privilege Violation, unlike `MOVE
  <ea>,SR` in the same file), `sr` itself confirmed completely
  unaffected (no CCR effect), a fallible destination write leaves
  `cpu` completely unchanged, adjacency against the CLR-shaped
  sibling opcode, determinism.
- **Dn (1 test)**: its own dedicated upper-16-bits-preserved test,
  the one property unique to the register destination.
- **PI/PD/DI/IX/AW/AL (6 tests)**: one basic-correctness test each,
  confirming the correct effective address and PC advancement per
  form.

13 tests total, extending the file's own existing 18 test functions
(40 checks) from R0285.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for all eight new MATCH
values before writing any test code: zero collisions.

## Address planning

New destination-form tests reuse the `0x100`-range for opcode
placement and `0x300`/`0x2FE` for destination memory, the same
convention this file's own existing source-form tests, and CLR's own
test file, already established.

## Regression validation

Every pre-R0286 test file requires **zero source edits** — verified
via `git diff --stat`. `test_cpu_move_sr.c` itself is extended, not a
new file created.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0286 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no changes

No new executable — `test_cpu_move_sr` is already registered from
R0285; this Release only extends its own existing source file.
