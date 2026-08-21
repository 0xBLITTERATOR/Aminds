# Technical Specification — Accuracy Classification
Release: R0230_CPU_Addq_Subq_Address_Register_Indirect

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0229.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0230 reproduces ADDQ.L/SUBQ.L
`#<data>,(An)`'s correct documented *effect*, including full,
data-dependent CCR computation.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new instruction-accuracy fact

**The `<ea>` memory-destination form computes FULL CCR, genuinely
different from R0229's own An-direct "flag completely untouched"
finding** — re-derived from the Musashi source rather than assumed to
extend R0229's own finding to every ADDQ/SUBQ form. Documented as a
positive claim, backed by dedicated regressions that confirm both the
Dn-direct AND An-direct shapes still decode through their own
handlers unaffected by this Release's new row, with the An-direct
check specifically re-confirming the CCR-untouched behavior persists
correctly.

**The "V and C never both set" structural fact (R0225/R0227) is
re-confirmed, not assumed to persist, at the `<ea>` memory-destination
form** — proven by dedicated boundary-sweep regression tests for both
mnemonics.

## Sec 20.1 / 20.4 — unchanged

ADDQ.L/SUBQ.L `#<data>,(An)` reads and writes through
`am_memory_read32`/`am_memory_write32`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism; every other addressing-mode
mechanism; PC-relative and Immediate forms; odd-`pc` Address Error
checking.
