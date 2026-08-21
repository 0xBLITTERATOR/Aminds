# Technical Specification — Accuracy Classification
Release: R0232_CPU_Addq_Subq_Postincrement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0231.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0232 reproduces ADDQ.L/SUBQ.L
`#<data>,(An)+`'s correct documented *effect*, including the
write-back-only-on-success ordering and full CCR computation.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely re-confirmed instruction-accuracy fact

**The write-back-only-on-success ordering** — re-derived from direct
inspection of EOR's own R0213 handler rather than assumed from Address
Register Indirect's own (no auto-modify at all) shape. A dedicated
regression proves a destination read failure leaves the address
register completely untouched, and a second confirms the increment
happens only AFTER a successful write.

**Non-collision with Address Register Indirect, proven not to
increment** — the dedicated regression checks not just that the AI
shape still decodes correctly, but explicitly that its own An register
is NOT incremented, positively distinguishing which handler actually
ran rather than inferring it from the result value alone.

## Sec 20.1 / 20.4 — unchanged

ADDQ.L/SUBQ.L `#<data>,(An)+` reads and writes through
`am_memory_read32`/`am_memory_write32`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (including A7's own byte-width
postincrement-by-2 exception, not yet observable at `.L` size); every
other addressing-mode mechanism; PC-relative and Immediate forms;
odd-`pc` Address Error checking.
