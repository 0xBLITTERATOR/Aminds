# Technical Specification — Validation Strategy
Release: R0011_CPU_Sub_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` (new file, new mnemonic, 47 checks) —
same dependency-free `[PASS]`/`[FAIL]` style, mirroring
`test_cpu_add.c`'s structure:

- returns OK, advances PC by 2, source register unchanged;
- basic difference correctness;
- register-field extraction both directions, full isolation
  (`poison_registers`);
- same-register source/destination **always yields exactly zero**
  (`SUB.L D3,D3`) - explicitly contrasted with R0010's data-dependent
  doubling case;
- N/Z at result boundaries;
- **V/C boundary matrix**: positive-negative overflow (V=1,C=1),
  negative-positive overflow (V=1,C=0), ordinary borrow (V=0,C=1),
  ordinary case (V=0,C=0) - a different operand pattern set than
  ADD.L's own matrix, proving V/C independence holds for subtraction
  too;
- X mirrors C (borrow) exactly, set and clear;
- system byte unaffected;
- misdecode regressions: a SUBA.L-shaped opcode (opmode `111`) does
  NOT match; SUB.B/SUB.W-shaped opmodes (`000`/`001`) with the same
  register fields do NOT match;
- determinism / repeated-execution reproducibility.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All ten pre-R0011 test files (`test_machine_skeleton.c`,
`test_cpu_reset.c`, `test_cpu_instruction_cycle.c`,
`test_cpu_moveq.c`, `test_cpu_clr.c`, `test_cpu_not.c`,
`test_cpu_swap.c`, `test_cpu_ext.c`, `test_cpu_move.c`,
`test_cpu_add.c`) require **zero source edits** - verified via
`git diff --stat` showing no changes.

Total: 422 checks passing across all eleven suites (375 pre-existing +
47 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0011 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 9th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files,
plus `am_status.h` and `am_memory.h`/`am_memory.c`.

## Boundary-value hand verification

The V/C boundary matrix in `sub_semantics.md` was independently
re-derived via a short Python script during Gate 4 (same discipline as
R0006/R0010's caught errors), confirming the test suite's expected
values before the suite was trusted.
