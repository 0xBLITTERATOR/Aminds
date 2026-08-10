# Technical Specification — Validation Strategy
Release: R0010_CPU_Add_Long

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (new file, new mnemonic, 50 checks) —
same dependency-free `[PASS]`/`[FAIL]` style as every prior suite:

- returns OK, advances PC by 2, source register unchanged;
- basic sum correctness;
- destination-register field vs source-register field not confused
  (asymmetric operands, both directions);
- same-register source/destination (`ADD.L D3,D3`, legal doubling -
  explicitly NOT a no-op, unlike MOVE's same-register case);
- N/Z at result-sign/zero boundaries;
- **V boundary matrix**: positive+positive->negative (V=1,C=0),
  negative+negative->positive-looking (V=1,C=1), unsigned wrap with no
  signed overflow (V=0,C=1), ordinary case (V=0,C=0) - proving V and C
  are computed independently, not derived from one another;
- **X mirrors C** exactly, both when set and when cleared (dedicated
  paired assertions - the first suite where X is actively computed,
  not merely left alone);
- system byte unaffected;
- misdecode regressions: an ADDA.L-shaped opcode (opmode `111`) does
  NOT match; ADD.B/ADD.W-shaped opmodes (`000`/`001`) with the same
  register fields do NOT match (protects the mask against a future
  ADD.B/W Release);
- determinism / repeated-execution reproducibility.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All nine pre-R0010 test files (`test_machine_skeleton.c`,
`test_cpu_reset.c`, `test_cpu_instruction_cycle.c`,
`test_cpu_moveq.c`, `test_cpu_clr.c`, `test_cpu_not.c`,
`test_cpu_swap.c`, `test_cpu_ext.c`, `test_cpu_move.c`) require **zero
source edits** - verified via `git diff --stat` showing no changes.
Unlike R0009, there is no same-mnemonic-extension exception this
Release: `test_cpu_add.c` is a new file for a new mnemonic.

Total: 375 checks passing across all ten suites (325 pre-existing +
50 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0010 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 8th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files,
plus `am_status.h` and `am_memory.h`/`am_memory.c`.

## Boundary-value hand verification

The V/C boundary matrix in `add_semantics.md` was independently
re-derived via a short Python script during Gate 4 (same discipline as
R0006's caught NOT.L opcode error), confirming the test suite's
expected values before the suite was trusted.
