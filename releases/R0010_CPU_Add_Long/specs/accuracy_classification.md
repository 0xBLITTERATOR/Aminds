# Technical Specification — Accuracy Classification
Release: R0010_CPU_Add_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0009.

## Selected level: Functional Accuracy

Unchanged from R0003-R0009. R0010 reproduces ADD.L Dn,Dn's correct
documented *effect*, including its full, data-dependent CCR
computation - not real bus-cycle timing (unconfirmed, same posture as
every prior Release).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row is an internal decode extension - ADR-0006
stands (8th consecutive Release re-verifying `am_machine.c`/
`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — a genuinely new instruction-accuracy fact

**Real, data-dependent V/C/X computation, for the first time.** Every
prior handler either left V and C unconditionally cleared, or (for
N/Z) copied a value's sign/zero-ness directly. ADD.L Dn,Dn computes V
(signed overflow) and C (unsigned carry) from the actual arithmetic,
and X for the first time at all - a correctness-critical computation
documented precisely, with hand-verified boundary values, in
`add_semantics.md`, and proven independently (not just implied) by a
2x2 V/C boundary matrix in `test_cpu_add.c`.

**No MOVEA-style adjacency hazard, stated explicitly as an absence.**
Unlike MOVE.L/B/W (R0008/R0009), which each had to document and test a
real adjacent-mnemonic exclusion, ADD's opmode field structurally
prevents any such collision at this match - documented as a positive
claim, not left as an unstated assumption, and backed by a dedicated
regression test (`test_add_does_not_misdecode_adda_shaped_opcode`).

## Sec 20.1 / 20.4 — unchanged

ADD.L Dn,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged (the handler never touches `memory`). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

ADD.B/ADD.W; SUB.L (deliberately deferred to R0011, not bundled - see
the Release Document, Section 2); ADDA.L/ADDA.W; any memory-addressing
form of ADD; ADDX; odd-`pc` Address Error checking.
