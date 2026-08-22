# Technical Specification — Accuracy Classification
Release: R0284_CPU_Move_Ccr

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0284 reproduces `MOVE <ea>,CCR`'s
correct documented *effect* across all twelve legal source addressing
modes.

## Sec 20.2 — the first of a deliberately-split three-form family

R0283's own Gate 0 research recommended splitting the remaining
`MOVE to/from SR/CCR` family across three Releases rather than one
oversized Release, citing R0268/R0282's own CCR-immediate/SR-
immediate split as precedent. This Release implements exactly the
first of those three, in the recommended order (unprivileged form
first).

## Confirming unprivileged status was a real verification step, not an assumption

R0281's own doc comment lists the real MC68000's complete eight-
instruction privileged list. `MOVE <ea>,CCR` (i.e. "MOVE to CCR") does
NOT appear in that list. This was checked directly against that
already-frozen doc comment before any handler code was written,
rather than assumed from general familiarity with the instruction set
— getting this wrong (treating an unprivileged instruction as
privileged, or vice versa) would be a real accuracy bug, not a
cosmetic one.

## Why copy-adaptation from MOVEA was the right approach, and what changed

MOVEA's own twelve source-`<ea>` handlers (R0261) are the closest
possible precedent: identical addressing-mode set, identical read
width (word), identical extension-word/PC-advancement shape per form.
The only two differences - no destination-register decode (CCR is
fixed) and no sign-extension (CCR uses only the raw low byte, not a
sign-extended value) - are both small, mechanical, and independently
verifiable per handler. This kept twelve handlers' worth of otherwise
error-prone effective-address arithmetic entirely reused rather than
re-derived, with all risk concentrated into two clearly-stated,
individually-testable changes.

## The "replace, not combine" distinction, tested explicitly

A CCR-writing instruction combining via a bitwise operator (like
ANDI/ORI/EORI's own R0268 forms) versus replacing outright (like this
Release's own MOVE) is exactly the kind of subtle semantic difference
that could be silently implemented wrong by pattern-matching too
eagerly against a "nearby" precedent. `test_move_ccr_ai_replaces_not_
combines` exists specifically to catch this: it seeds a CCR value
whose bits do NOT overlap with the source's own bits, so a wrongly
combined result would be visibly different from a correctly replaced
one.

## A build-system bug, caught and fixed immediately, not silently worked around

The first `verify` run failed with a shell error ("cannot open ea: No
such file") caused by a literal `<ea>` inside a `COMMAND ... echo`
string in `CMakeLists.txt`, which the shell interpreted as input
redirection. This was corrected to plain "ea" (no angle brackets) in
that one echo string only - every doc comment, spec file, and release
document elsewhere in this codebase continues to use `<ea>` freely,
since only shell-interpreted `COMMAND` strings are affected. Stated
here explicitly per this project's own established discipline of
documenting build/test-run surprises rather than silently patching
past them.

## What remains deferred, stated honestly

- **`MOVE <ea>,SR`, `MOVE SR,<ea>`.** Each its own future Release.
- **Address Error, Interrupts/autovectoring.** ADR-0009's own two
  remaining named candidates.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. This Release adds twelve internal decode extensions. Re-
verified via an empty `git diff` on `am_machine.c`/`am_machine.h`.

## Sec 20.4 — unchanged

Remains not-yet-applicable.
