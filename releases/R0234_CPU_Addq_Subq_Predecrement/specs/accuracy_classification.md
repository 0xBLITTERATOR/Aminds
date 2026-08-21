# Technical Specification — Accuracy Classification
Release: R0234_CPU_Addq_Subq_Predecrement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0233.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0234 reproduces ADDQ.L/SUBQ.L
`#<data>,-(An)`'s correct documented *effect*, including the
decrement-before-access ordering and full CCR computation.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely re-confirmed instruction-accuracy fact

**The decrement-before-access ordering** — re-derived from direct
inspection of EOR's own R0215 handler rather than assumed by
mechanical mirror-image reasoning from Postincrement's own shape. A
dedicated test proves the operation reads/writes at the NEW
(decremented) address, not the original, using an explicit poison
value at the original address to prove it stays untouched - not just
checking the final register value, which alone couldn't distinguish
"decremented then operated on the new address" from "operated on the
old address then decremented."

**Non-collision with Postincrement, proven by direction of side
effect, not just result value** — the dedicated regression confirms
the Postincrement shape INCREMENTS (not decrements) its own An,
positively distinguishing which handler ran.

**A genuine test-authoring bug, specific to Predecrement's own
addressing shape, caught and fixed during Gate 4** — an opcode/data
address collision that could not have occurred for any prior
mechanism's own equivalent test, since Predecrement's own operand
address (`An - 4`) is the first `<ea>` shape in ADDQ's/SUBQ's own
history that doesn't equal `An` directly.

## Sec 20.1 / 20.4 — unchanged

ADDQ.L/SUBQ.L `#<data>,-(An)` reads and writes through
`am_memory_read32`/`am_memory_write32`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (including A7's own byte-width
predecrement-by-2 exception, not yet observable at `.L` size); every
other addressing-mode mechanism; PC-relative and Immediate forms;
odd-`pc` Address Error checking.
