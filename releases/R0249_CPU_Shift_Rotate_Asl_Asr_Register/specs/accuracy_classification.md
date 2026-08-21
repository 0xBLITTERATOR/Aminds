# Technical Specification — Accuracy Classification
Release: R0249_CPU_Shift_Rotate_Asl_Asr_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0248.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0249 reproduces `ASL`/
`ASR Dx,Dy`'s correct documented *effect*, for the register-count,
Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new CCR shape, proven with dedicated tests per branch

**The `count == 0` branch's own "X left untouched" behavior proven
with a poisoned-`X` test per mnemonic** - `X` is preset to a known SET
value before executing a `count == 0` instruction, confirming it
survives unchanged while `C` is freshly cleared. A test that merely
checked `X` matched some expected value without first poisoning it
could not distinguish "X genuinely untouched" from "X happens to equal
the poison value by coincidence" - the same discipline ROL's own
R0247 X-independence tests established, applied here to a
count-dependent branch instead of an entire mnemonic.

**The `count >= 32` divergence between ASL and ASR proven with
dedicated per-mnemonic tests, not assumed to be symmetric** - ASL's
own `C`/`X` depend on `count == 32` EXACTLY (a dedicated test uses
`count = 40` with a bit-0-set operand to prove `C`/`X` clear
unconditionally past 32), while ASR's own `C`/`X` depend only on the
sign bit for every count `>= 32` alike (a dedicated test uses
`count = 40` with a bit-0-clear, sign-bit-set operand to prove `C`/`X`
still set). Testing only `count == 32` for both mnemonics could not
have revealed this genuine divergence.

**The result-value formulas were independently verified before any
test file was written**: a 1152-case numeric cross-check against an
independently-coded bit-by-bit reference implementation (see
`asl_asr_register_semantics.md` for the full method).

**Zero test-authoring bugs** - all checks passed on the first
build/test run for both extended files.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

The remaining six register-count Shift/Rotate mnemonics. `.B`/`.W`
sizes for the register-count form. Every Memory `<ea>` destination
form.
