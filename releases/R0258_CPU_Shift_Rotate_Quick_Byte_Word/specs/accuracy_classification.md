# Technical Specification — Accuracy Classification
Release: R0258_CPU_Shift_Rotate_Quick_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to
R0245-R0248.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0258 reproduces every quick-count
Shift/Rotate mnemonic's correct documented *effect* at `.B` and `.W`
sizes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 16 new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — a genuine C-level undefined-behavior hazard found and resolved BEFORE it could reach committed code

This Release's own numerical pre-verification discipline (a
standalone C program cross-checking every derived closed-form formula
against an independent bit-by-bit reference across 2304 cases, run
BEFORE any handler code was written) caught something no prior
Release's own pre-verification pass has surfaced: a genuine undefined-
behavior hazard (a negative shift amount) in the naive generalization
of ASL's own V-flag formula to byte width at the quick-count form's
own maximum data value. This is a stronger outcome than the usual
"catches a wrong numeric answer" - an undefined negative shift is not
merely incorrect, it is a category of bug that could produce different
results across compilers, optimization levels, or platforms, silently.

The fix was not derived from first principles alone: Musashi's own
`asl,8,s,.` reference handler was consulted directly, and its own
explicit `&& shift < 8` guard - present ONLY in the byte-size variant,
absent from `,16,`/`,32,` - independently confirmed both that the
boundary is real hardware behavior (not an artifact of this codebase's
own formula choice) and the exact correct resolution (bypass the
all-ones comparison at this boundary). This is the Emu68/Musashi
secondary-cross-check policy working exactly as intended: never a
primary source, but decisive for resolving a genuinely ambiguous
implementation question against a proven reference implementation.

**Every boundary case is proven by a dedicated test using an operand
value chosen specifically to distinguish the correct formula from the
tempting-but-wrong naive generalization** - not merely a value that
happens to produce the right answer under either formula. ASL.B's own
test uses `0xFF` (a value whose bits are all identical), which the
naive "all-bits-equal implies V clear" generalization would get wrong.

**Two test-authoring arithmetic errors of my own were caught by the
harness on this Release's own first build/test run** - both wrong
hand-computed expected values in test assertions (not handler defects;
both underlying handlers had already passed the numerical
pre-verification), diagnosed and corrected immediately. This is
recorded plainly in the Release Document's own Section 9, breaking an
eighteen-Release streak (R0240-R0257) of zero test-authoring bugs -
worth noting honestly rather than only reporting clean runs, per the
project's own stated preference for transparent process documentation
over a curated narrative.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

The register-count form's own byte/word "second wave" - not yet
Gate-0-researched for its own equivalent width-boundary questions.
