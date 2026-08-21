# Technical Specification — Accuracy Classification
Release: R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0255.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0256 reproduces `BTST`/`BCHG`/
`BCLR`/`BSET #<data>,<ea>`'s correct documented *effect*, for all six
remaining data-alterable Memory `<ea>` submodes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 24 new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the extension-word ordering claim finally proven, not merely restated

**R0255's own documentation explicitly flagged that its own AI-only
scope could not prove the two-extension-word ordering.** This
Release's own DI/IX/AW/AL tests close that gap directly - each uses
DELIBERATELY DIFFERENT numeric values for the bit number and the
addressing computation (e.g. bit number `2` with displacement `16`),
so that a swapped-order implementation would produce an observably
WRONG result rather than coincidentally passing. This is the same
"use inputs that could not accidentally validate a wrong
implementation" discipline this project has applied consistently
since its earliest Releases (e.g. the two-sided X-independence tests
at R0247), applied here specifically to an ORDERING claim rather than
a value claim.

**The bit-number extension-word failure is proven per handler, not
assumed to generalize from R0255's own AI-form proof** - each of the
24 new handlers gets its own dedicated failure test, confirming that
handler's own early-return path is correctly wired, even though the
underlying mechanism (read at `pc + 2`, return early on failure) is
structurally identical across all of them.

**Zero test-authoring bugs** - all 120 new checks passed on the first
build/test run across all four extended files, the seventeenth
consecutive clean Release in this segment (R0240-R0256).

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

BTST's own PC-relative control addressing - the one remaining Bit
Manipulation gap, applicable to BTST alone since it never writes back.
