# Technical Specification — Accuracy Classification
Release: R0248_CPU_Shift_Rotate_Roxl_Roxr_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0247.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0248 reproduces `ROXL`/
`ROXR #<data>,Dn`'s correct documented *effect*, for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new CCR shape, proven with two-sided pairs

**`X`'s own role as both a rotation INPUT and a fresh OUTPUT proven
with dedicated two-sided test pairs per mnemonic, not single tests.**
For the "X as input" property: the SAME operand value tested with `X`
starting clear vs. set produces two different results, isolating old
`X`'s own contribution from the operand's own bits — a single test
using one `X` starting value could not rule out the vacated bit simply
always being zero-filled (ROL/ROR's own R0247 shape) or always being
some fixed constant. For the "C and X set together as a fresh output"
property: one test where old `X` starts CLEAR yet the rotation sets
both new `C` and `X` TOGETHER, and a second where old `X` starts SET
yet the rotation CLEARS both together — ruling out an implementation
that treats `X` as independent (copying ROL's/ROR's own R0247 shape by
mistake) or that updates only `C` and leaves the old `X` value
standing.

**The result-value formulas — the one part of this Release genuinely
without precedent in the codebase — were independently verified before
any test file was written**: a 256-case numeric cross-check against an
iterative single-bit reference implementation (see
`roxl_roxr_semantics.md` for the full method), specifically resolving
the ROXR formula, which lacked a fully independent hand-verified
numeric trace during derivation.

**Zero test-authoring bugs, the fourth consecutive Shift/Rotate
Release to apply R0245's own MATCH-constant lesson correctly** — both
constants verified by direct arithmetic before any handler code was
written.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`.B`/`.W` sizes; the register-count form; every Memory `<ea>`
destination form.
