# Technical Specification — Validation Strategy
Release: R0012_CPU_Cmp_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_cmp.c` (new file, new mnemonic, 41 checks) —
same dependency-free `[PASS]`/`[FAIL]` style, mirroring
`test_cpu_sub.c`'s structure, but the defining new property gets the
most prominent tests:

- returns OK, advances PC by 2;
- **destination register is NOT modified** - the defining property,
  asserted before anything else;
- **source register is NOT modified**;
- **poison test proves EVERY register is completely unchanged** -
  stronger than SUB's "targets correct registers only," since CMP
  never writes any register at all;
- N/Z at result boundaries (observable only via flags, since the
  computed result itself is never stored);
- **V/C boundary matrix** - the same four operand patterns as
  `test_cpu_sub.c`'s own matrix (deliberately reused, since the
  underlying formula is textually identical), independently
  re-verified rather than assumed correct by inheritance - a
  copy-paste sign error transplanting SUB.L's formula would be a real,
  easy, silent mistake here;
- **X is left unaffected**, both when it started set and when it
  started clear - mirrors MOVE's `leaves_x_unaffected` tests, NOT
  SUB's `x_mirrors_c` tests, even in the same test case where C is
  set;
- system byte unaffected;
- same-register source/destination (`CMP.L D3,D3`) is legal, always
  sets Z, and modifies **nothing at all** - contrasted explicitly with
  SUB.L D3,D3's "always writes zero" fact;
- misdecode regressions: a CMPA.L-shaped opcode (opmode `111`) does
  NOT match; CMP.B/CMP.W-shaped opmodes (`000`/`001`) do NOT match; an
  opmode-`100`-shaped opcode (CMPM's territory, structurally different
  from ADD/SUB's own opmode 100-110 forms) does NOT match;
- determinism / repeated-execution reproducibility.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All eleven pre-R0012 test files require **zero source edits** -
verified via `git diff --stat` showing no changes.

Total: 463 checks passing across all twelve suites (422 pre-existing +
41 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0012 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 10th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files,
plus `am_status.h` and `am_memory.h`/`am_memory.c`.

## Boundary-value hand verification

The V/C boundary matrix in `cmp_semantics.md` was independently
re-derived via a short Python script during Gate 4 (same discipline as
R0006/R0010/R0011's caught errors), confirming the test suite's
expected values before the suite was trusted - specifically important
here since the formula was copied from SUB.L's code shape.
