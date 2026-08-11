# Technical Specification — Validation Strategy
Release: R0021_CPU_Program_Control_Bcc

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_bcc.c` (new file, 25 `CHECK` call sites):

**Generic mechanism (via BEQ as the representative condition — the
mechanism itself is identical across all fourteen and was already
proven for BRA's own case in R0020):**
- taken/not-taken byte-form displacement
- taken/not-taken word-form displacement, confirming the not-taken
  path correctly skips the FULL instruction (`base + 2`, not `base`)
- extension word still read (and still able to fail) even when the
  branch will not be taken, and when it will be — two dedicated tests
- full register isolation (`poison_registers`)
- `sr` byte-identical before and after, both taken and not-taken
- misdecode regressions: BRA-shaped (`0x60xx`) and BSR-shaped
  (`0x6100`) opcodes are not swallowed by any Bcc row
- determinism, and reproducibility across a mixed taken/not-taken
  two-hop sequence

**Exhaustive per-condition truth tables (the highest-priority
verification this Release performs):** all fourteen conditions, each
checked against all sixteen N/Z/V/C combinations via a shared
`run_truth_table` helper, with each condition's expected result
computed by an independently-phrased function (not copied from
`am_cpu.c`'s own boolean expressions) - 224 individual pass/fail
assertions, one `CHECK` call site.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## The R0020-anticipated correction to `test_cpu_bra.c`

`test_bra_does_not_misdecode_bcc_lowest_shaped_opcode` and
`..._highest_shaped_opcode` are updated in place: same names, same
constants (`OPCODE_BCC_LOWEST_SHAPE`/`HIGHEST_SHAPE`), new assertions
proving BHI's and BLE's own real effects (`0x6200` → branch taken to
`base`; `0x6F00` → branch not taken, `pc = base + 2`) instead of
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Net check-count change: zero (2
removed, 2 added, in each of the two tests). See
`bcc_semantics.md` for the full derivation of why these specific
outcomes are correct given a freshly-initialized `cpu`/`memory` pair.

## Regression validation

All fifteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_bcc.c` (new file) and `test_cpu_bra.c` (the planned,
R0020-anticipated correction) show diffs.

Total: 1125 `CHECK` call sites across all seventeen suites (1100
pre-existing + 25 new in `test_cpu_bcc.c`; `test_cpu_bra.c`'s own
count is unchanged at 28). The true number of individual runtime
assertions is higher once the truth tables' own 224 iterations are
counted - visible in the printed test log, not in the call-site count
this project's documentation has consistently used as its "total
checks" figure since R0001.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0021 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 19th consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, each of the fourteen
condition formulas in `am_cpu.c` was cross-checked by hand against the
verified formula table in `bcc_semantics.md` during Gate 4, confirming
each handler's own one-line `condition_true` expression matches its
mnemonic's documented formula exactly - independent of, and prior to
trusting, the exhaustive truth-table tests passing (a passing test
that was itself derived from a transcription of the same wrong
formula would not have caught a shared transcription error; the
test file's own formulas were deliberately phrased differently from
`am_cpu.c`'s own expressions specifically to reduce this risk, and the
hand cross-check against the source table is the final independent
confirmation).
