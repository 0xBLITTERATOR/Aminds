# Technical Specification — Accuracy Classification
Release: R0252_CPU_Shift_Rotate_Roxl_Roxr_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0251.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0252 reproduces `ROXL`/
`ROXR Dx,Dy`'s correct documented *effect*, for the register-count,
Dn-destination, `.L`-size-only form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new CCR shape, proven with an equivalence test pair (not a divergence test, unlike R0251)

**The `orig_shift == 0` vs. `orig_shift == 33` EQUIVALENCE proven with
a dedicated same-value test pair per mnemonic, in BOTH starting-X
states** - this is the mirror image of R0251's own divergence-proving
test: where ROL/ROR needed to demonstrate two inputs produce
DIFFERENT C outcomes despite an identical destination value, ROXL/ROXR
need to demonstrate the SAME two-input shape produces IDENTICAL
outcomes. Testing only one starting X value could not rule out an
implementation that happens to produce matching C values by
coincidence (e.g. one that always clears C, which would happen to
"match" if X started clear) - the two-sided pair (X = 1 and X = 0,
each tested across both `orig_shift` values) positively demonstrates
`C` genuinely mirrors X's own current value in both cases, not a
fixed constant.

**The `effective_shift == 32` boundary - the specific value the
implementation special-cased to avoid undefined-behavior shifts by 32
- exercised with a dedicated test per mnemonic**, not merely trusted
because the general 1-31 formula happened to look similar.

**The old-X-rotates-into-a-general-position mechanic - not just the
single-bit-position case the quick-count form's own R0248 tests
exercised - proven with a dedicated `effective_shift = 2` test per
mnemonic**, generalizing the finding to any rotation amount rather
than assuming the single-position case implies the general one.

**The result-value formulas were independently verified before any
test file was written**: a 1152-case numeric cross-check extending
R0248's own quick-count verification (previously only `data` 1-8) to
the full `shift` range 1-32 this Release's own register-count form
requires (see `roxl_roxr_register_semantics.md`).

**Zero test-authoring bugs** - all checks passed on the first
build/test run for both extended files, completing the entire
register-count Shift/Rotate family across four Releases (R0249-R0252)
without a single reactive fix.

## Sec 20.1 / 20.4 — unchanged

Neither handler performs any Memory access at all - ADR-0005's
"CPU↔Memory only" scope is trivially unaffected. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`.B`/`.W` sizes for the register-count form. Every Memory `<ea>`
destination form.
