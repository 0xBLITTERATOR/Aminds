# Technical Specification — Validation Strategy
Release: R0024_CPU_Program_Control_Dbcc

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_dbcc.c` (new file, 27 `CHECK` call sites):

**Generic mechanism (via DBEQ as a representative condition):**
condition-true fall-through without decrementing; condition-false
decrement-and-branch when not expired; condition-false fall-through
when the counter expires (`0x0000 → 0xFFFF` wraparound); upper-word
preservation; extension-word-read failure confirmed in BOTH the
condition-true and condition-false cases (proving the read genuinely
happens first, unconditionally); full register isolation
(`poison_registers`); `sr` byte-identical before and after; misdecode
regression from DBcc's own side (`OPCODE_ST_SHAPE`, proving ST's own
real effect runs, not DBT's); determinism.

**The classic loop test:** a self-referential `DBRA D0` (branching
back to its own address) executed three times in sequence, confirming
`D0` and `pc` both match the documented "counter + 1 iterations"
behavior at every step, not just the final state.

**Exhaustive per-condition truth tables:** all sixteen conditions,
each checked against all sixteen N/Z/V/C combinations, verifying BOTH
the resulting register value and `pc` together per combination - 256
individual pass/fail assertions.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## The R0023-anticipated correction to `test_cpu_scc.c`

`test_scc_does_not_misdecode_dbt_shaped_opcode` is updated in place:
same name, same constant (`OPCODE_DBT_SHAPE`), new assertion proving
DBT's own real effect (`AM_OK`, `D0` unchanged, `pc = base + 2`)
instead of `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Net check-count change:
+1 (2 removed, 3 added, since the corrected test also confirms `D0`'s
own preservation, a fact the original rejection-path test didn't need
to check).

## A test-authoring mistake, corrected before freeze

This Release's own first draft of `test_dbcc_does_not_misdecode_st_shaped_opcode`
incorrectly asserted `AM_ERROR_OPCODE_NOT_IMPLEMENTED` for `0x50C0`
(ST's own real opcode, live since R0023). The build's own `[FAIL]`
output caught this immediately; corrected to assert ST's own real
effect instead. See `dbcc_semantics.md` for the full account of why
this is a distinct category from a production defect.

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_dbcc.c` (new file) and `test_cpu_scc.c` (the planned,
R0023-anticipated correction) show diffs.

Total: 1238 `CHECK` call sites across all twenty suites (1210
pre-existing test_cpu_scc.c-inclusive count + 27 new + 1 net change in
test_cpu_scc.c's own corrected test).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0024 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 22nd consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, the `MASK` value (`0xFFF8`)
was directly compared against R0023's own corrected Scc constants
during Gate 4 - byte-for-byte identical shape, confirming the reuse is
exact, not merely "close enough." This is the same "don't just trust
that it compiles and passes" discipline every prior boundary-sensitive
Release has applied, here specifically motivated by R0023's own
two-wrong-attempts history with this exact kind of constant.
