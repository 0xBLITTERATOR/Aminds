# Technical Specification — Accuracy Classification
Release: R0225_CPU_Addq_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0224.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0225 reproduces ADDQ.L
#<data>,Dn's correct documented *effect*, including its full,
data-dependent CCR computation — not real bus-cycle timing
(unconfirmed, same posture as every prior Release).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row is an internal decode extension - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new instruction-accuracy fact

**The quick-data-field encoding rule (`0` means `8`, not `0`)**,
confirmed via direct Musashi source inspection rather than assumed
from the Motorola PRM's own prose description alone, and tested
explicitly (`test_addq_l_data_field_zero_means_eight`).

**A genuinely new CCR structural fact: V and C can never both be set
by ADDQ.L**, since the quick data operand is always positive and
small (1-8) — unlike general ADD.L Dn,Dn, which can set both
simultaneously. Documented with a hand-derived boundary argument in
`addq_semantics.md` and proven by a dedicated sweep-based regression
test, not just a single example.

**No MOVEA/ADDA-style adjacency hazard is left unstated**: ADDQ's own
mode-001 exclusion is a real mode-field adjacency (unlike ADD's
opmode-based exclusion), documented as a positive claim and backed by
a dedicated regression test proving `cpu` is completely untouched on
rejection.

## Sec 20.1 / 20.4 — unchanged

ADDQ.L #<data>,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged (the handler never touches `memory`). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

ADDQ.B/ADDQ.W; SUBQ.L/B/W; the ADDQ-to-An form; any memory-addressing
form of ADDQ; odd-`pc` Address Error checking.
