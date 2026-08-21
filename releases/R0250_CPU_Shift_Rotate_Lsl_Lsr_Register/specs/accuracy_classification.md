# Technical Specification — Accuracy Classification
Release: R0250_CPU_Shift_Rotate_Lsl_Lsr_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0249.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0250 reproduces `LSL`/
`LSR Dx,Dy`'s correct documented *effect*, for the register-count,
Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — genuine divergences from ASL/ASR proven with dedicated tests, not assumed

**LSL's own "V always clear even at count >= 32" proven with a
dedicated test using the exact operand that would set V for ASL** -
`0x80000000` with a count `>= 32`, directly contrasting against R0249's
own finding for the identical operand.

**LSR's own "count > 32 clears C/X unconditionally" proven with a
dedicated test directly contrasting against ASR's own R0249 finding** -
`count = 40` with bit 31 set, which for ASR would leave `C`/`X` SET
(the sign persists across every count `>= 32`), but for LSR clears
both (only `count == 32` exactly reads the top bit). Testing only
`count == 32` for LSR would not have surfaced this divergence from
ASR - it required a second test using a count strictly greater than
32.

**The result-value formulas were independently verified before any
test file was written**: the same 1152-case numeric cross-check
methodology R0249 established (see
`lsl_lsr_register_semantics.md`).

**Zero test-authoring bugs** - all checks passed on the first
build/test run for both extended files.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

The remaining four register-count Shift/Rotate mnemonics (ROL/ROR,
ROXL/ROXR - confirmed via this Release's own Gate 0 to need separate
scoping, given their genuinely different branch architecture). `.B`/
`.W` sizes for the register-count form. Every Memory `<ea>`
destination form.
