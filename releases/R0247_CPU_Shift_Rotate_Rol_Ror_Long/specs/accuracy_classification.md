# Technical Specification — Accuracy Classification
Release: R0247_CPU_Shift_Rotate_Rol_Ror_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0246.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0247 reproduces `ROL`/
`ROR #<data>,Dn`'s correct documented *effect*, for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new CCR shape, proven with a two-sided test pair

**X's own complete independence from Rotate proven with TWO dedicated
tests per mnemonic, not one** — the first test proves X survives
unchanged when C happens to be SET by the same call; the second proves
X survives unchanged when C is CLEAR. A single test in either
direction alone could not rule out an implementation that
coincidentally clears X, or one that copies the OLD C value forward,
or one that always sets X to some fixed value - the two-sided pair
positively demonstrates X is genuinely orthogonal to this
instruction's own C computation.

**The wrapped-bit preservation proven by direct contrast against the
corresponding shift instruction** — each mnemonic's own test shows the
bit that would be LOST by ASL/ASR is instead correctly PRESERVED
(wrapped to the other end) by ROL/ROR, using the identical operand
value in both comparisons.

**Zero test-authoring bugs, the third consecutive Shift/Rotate Release
to apply R0245's own MATCH-constant lesson correctly** — both
constants verified by direct arithmetic before any handler code was
written.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`.B`/`.W` sizes; the register-count form; ROXL/ROXR; every Memory
`<ea>` destination form.
