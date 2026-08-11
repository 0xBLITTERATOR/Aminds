# Technical Specification — Validation Strategy
Release: R0023_CPU_Program_Control_Scc

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_scc.c` (new file, 20 `CHECK` call sites):

**Generic mechanism (via SEQ as a representative condition):**
true/false byte-set results, upper-3-bytes preservation, full register
isolation (`poison_registers`), pc advances by exactly 2 (no extension
word, unlike Bcc's own word form), `sr` byte-identical before and
after, determinism, reproducibility.

**ST and SF (dedicated tests):** each confirmed to produce their own
fixed result regardless of `sr`'s own N/Z/V/C contents - the two
conditions with no data dependency at all.

**Misdecode regression:** a DBT-shaped opcode (`0x50C8`, DBcc's own
`11001` marker one bit over from Scc's own `11000`) is rejected, not
misdecoded as ST.

**Exhaustive per-condition truth tables (the check that caught this
Release's own mask bug):** all sixteen conditions, each checked
against all sixteen N/Z/V/C combinations via a shared `run_truth_table`
helper (the same one R0021 introduced for Bcc, reused here with the
observable effect changed from "pc" to "the resulting byte value"),
with each condition's expected result computed by an independently-
phrased function - 256 individual pass/fail assertions.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## The mask bug's own discovery process, as validation evidence

The first build of this Release's own test suite failed 130 of the
(eventually) 256 truth-table checks, in a pattern that directly
implicated the `MASK` constant rather than any individual condition's
formula (see `scc_semantics.md` for the full pattern analysis). A
second attempted fix was rebuilt and re-run, ALSO failed (130
failures, a different but equally systematic pattern), before the
correct fix was found and verified with zero failures. This
iterative, test-driven correction process is itself part of this
Release's own validation evidence - not a deviation from the process,
but the process working as intended.

## Regression validation

All seventeen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_scc.c` (new file) shows a diff.

Total: 1210 `CHECK` call sites across all nineteen suites (1190
pre-existing + 20 new). The true number of individual runtime
assertions is higher once the sixteen truth tables' own 256 iterations
are counted.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0023 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 21st consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan (and unusually explicitly,
given this Release's own history of two wrong `MASK` attempts that
each still "sort of" ran without crashing), the final `MASK` value
(`0xFFF8`) was re-derived by hand directly from the bit layout during
Gate 4 - not merely accepted because the test suite happened to pass
after the third attempt. This is stated as a general principle worth
carrying forward: when a value has already been wrong twice, a third
passing test run is necessary but not sufficient confidence; an
independent re-derivation is required too.
