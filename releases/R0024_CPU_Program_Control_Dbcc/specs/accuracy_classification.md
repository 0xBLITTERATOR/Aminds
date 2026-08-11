# Technical Specification — Accuracy Classification
Release: R0024_CPU_Program_Control_Dbcc

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0023.

## Selected level: Functional Accuracy

Unchanged from R0003-R0023. R0024 reproduces all sixteen DBcc
conditions' correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — reusing a corrected lesson directly, verified not
merely copied

R0023's own `MASK` derivation went through two wrong attempts before
the correct `0xFFF8` shape was found (see R0023's own
`scc_semantics.md`). This Release reuses that exact shape for DBcc's
own sixteen rows - the acceptance criteria explicitly require
confirming the `MASK` value BY DIRECT COMPARISON against R0023's own
corrected constants, not merely trusting that "it looks similar
enough" (the same trust-but-verify posture that would have caught
R0023's own first wrong attempt earlier, had it been applied then).
The exhaustive truth-table suite (256 combinations) is the same
safety net R0023's own bug depended on to be caught at all - reused
here even though no bug was expected, since "no bug expected" was
also true (and wrong) for R0023's own first two attempts.

## Sec 20.2 — the classic DBRA loop test as the strongest correctness
statement this Release makes

Every other test in this Release's own suite examines a single
instruction execution in isolation. `test_dbra_classic_loop_terminates_after_counter_plus_one_iterations`
is the exception: it executes the SAME instruction three times in a
row, tracing both `pc` and the register across the full sequence. This
is the single test that would fail if the decrement, the branch-
target computation, or the `!= 0xFFFF` comparison were even subtly
wrong in a way that a single-shot test might miss (e.g. an off-by-one
in the expiry check that still "looks right" for one iteration but
diverges over a real loop).

## Sec 20.2 — a test-authoring mistake, distinguished precisely from a
production bug

See `dbcc_semantics.md` for the full account: an early version of this
Release's own misdecode-regression test incorrectly treated `ST`
(real since R0023) as if it were still unimplemented. This is recorded
as its own distinct category, not conflated with the Scc mask bug or
any prior "own regression opcode now real" correction - it was a
mistake in the TEST's own premise, caught before it could hide a real
production defect, not a defect in `am_cpu.c` itself.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 22nd consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

DBcc's own extension-word read continues through `am_memory_read16`,
ADR-0005's "CPU↔Memory only" scope unchanged. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

The full-EA forms of anything; JMP, JSR; RTE, RTD; any memory-
addressing-mode form of anything; odd-`pc` Address Error checking;
cycle-accurate timing.
