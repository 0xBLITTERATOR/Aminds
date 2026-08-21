# Technical Specification — Accuracy Classification
Release: R0226_CPU_Addq_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0225.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0226 reproduces ADDQ.B/W
#<data>,Dn's correct documented *effect*, including full,
data-dependent CCR computation at each narrow width - not real
bus-cycle timing.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Two new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new instruction-accuracy fact

**The byte-width "ADDQ to An" adjacency is RESERVED/ILLEGAL, not a
real mnemonic** - re-derived from the Motorola PRM/Musashi source
rather than assumed from the word-width case, the same distinction
MOVE.B's own R0009 already drew for MOVEA.B. Documented as a positive
claim, not left as an unstated assumption, and backed by a dedicated
regression test alongside the genuine word-width ADDQ-to-An
regression.

**The "V and C never both set" structural fact (R0225) is
re-confirmed, not merely assumed to persist, at byte and word width**
- proven by two additional dedicated boundary-sweep regression tests,
one per size.

## Sec 20.1 / 20.4 — unchanged

ADDQ.B/W #<data>,Dn is register-only; the opcode fetch itself
continues through `am_memory_read16`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

SUBQ.B/W; ADDQ to An at either size; any memory-addressing form of
ADDQ; odd-`pc` Address Error checking.
