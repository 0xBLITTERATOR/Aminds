# Technical Specification — Validation Strategy
Release: R0016_CPU_Logical_And_Or_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two new files, `tests/machine/test_cpu_and.c` (34 checks) and
`tests/machine/test_cpu_or.c` (34 checks) — one file per mnemonic,
same convention `test_cpu_clr.c`/`test_cpu_not.c`/`test_cpu_swap.c`
set for R0006's own bundled Release. Same dependency-free
`[PASS]`/`[FAIL]` style. Per mnemonic:

- basic value correctness, source unchanged, register-field extraction
  both directions, full isolation (`poison_registers`);
- same-register source/destination: value numerically unchanged, but
  N/Z/V/C still freshly computed (starting from poisoned `sr`) - not a
  flags no-op;
- N/Z at result-sign/zero boundaries;
- V and C unconditionally cleared - **a single test, not a boundary
  matrix** (unlike ADD/SUB/CMP, R0010-R0015): they never vary with
  input, so there is nothing to enumerate;
- X unaffected, both starting states;
- system byte unaffected;
- misdecode regression: an opmode-011-shaped opcode (MULU.W's/DIVU.W's
  own territory, a genuinely different instruction family, not an
  "xxxA" adjacency) is rejected, not misdecoded;
- determinism / repeated-execution reproducibility.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All twelve prior test files require **zero source edits** - verified
via `git diff --stat` showing no changes, **including
`test_cpu_cmp.c`**: the EOR/CMPM finding recorded in
`logical_semantics.md` is for a future Release's own Gate 0, not acted
on here.

Total: 780 checks passing across all fourteen suites (712 pre-existing
+ 68 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0016 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 14th consecutive Release.

## No boundary-matrix verification needed

Unlike every arithmetic Release since R0010, there is no boundary
matrix to hand/script-verify here: V and C are unconditionally
cleared, confirmed by a single assertion per mnemonic rather than a
set of hand-derived operand combinations.
