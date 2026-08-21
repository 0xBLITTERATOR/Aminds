# Technical Specification — Accuracy Classification
Release: R0251_CPU_Shift_Rotate_Rol_Ror_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0250.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0251 reproduces `ROL`/
`ROR Dx,Dy`'s correct documented *effect*, for the register-count,
Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new CCR shape, proven with a same-value/divergent-C test pair

**The `orig_shift == 0` vs. `orig_shift == 32` divergence proven with a
dedicated test per mnemonic using the IDENTICAL destination value in
both cases** - a single test using only one of the two `orig_shift`
values could never distinguish "C is unconditionally cleared whenever
the destination is a no-op" (an incorrect implementation that
conflates the two cases) from "C depends on WHICH KIND of no-op
occurred" (the correct, independently re-derived behavior). The two
tests together use the SAME `D0` value in both instructions,
positively isolating the divergence to the count register's own value
(`0` vs. `32`) rather than any difference in the operand.

**`X`'s own complete independence re-confirmed for the register-count
form using the same two-sided test pair ROL's/ROR's own R0247
quick-count tests established** - not assumed to transfer merely
because the underlying mechanism (rotation) is unchanged.

**The result-value and C formulas were independently verified before
any test file was written**: a 1152-case numeric cross-check against a
reference that performs the rotation the LONG way (one bit at a time,
`orig_shift` times, without pre-reducing modulo 32) - this specific
choice positively confirms the periodicity assumption itself, not just
the resulting formula (see `rol_ror_register_semantics.md`).

**Zero test-authoring bugs** - all checks passed on the first
build/test run for both extended files, despite this Release
introducing the most structurally different branch shape of any
register-count Shift/Rotate Release so far.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

ROXL's/ROXR's own register-count form. `.B`/`.W` sizes for the
register-count form. Every Memory `<ea>` destination form.
