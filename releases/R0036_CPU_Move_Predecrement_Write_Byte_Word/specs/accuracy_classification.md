# Technical Specification — Accuracy Classification
Release: R0036_CPU_Move_Predecrement_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0035.

## Selected level: Functional Accuracy

Unchanged from R0003-R0035. R0036 reproduces `MOVE.B Dn,-(An)`'s and
`MOVE.W Dn,-(An)`'s correct documented *effect*, including the real A7
byte-size predecrement exception reapplied on write-back — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the full read/write × byte/word/long matrix
for all three addressing-mode mechanisms built so far (plain indirect,
postincrement, predecrement) — twelve cells, all now filled. This is
a structural milestone within the CPU Architecture milestone, not just
another instruction pair.

## Sec 20.2 — reuse justified by semantic role, not just value, this
time in the OTHER direction

R0033 established: don't reuse a helper across two DIFFERENT
mechanisms just because computed values coincide. This Release tests
the opposite edge of that same precedent — reusing
`predecrement_byte_amount` across the READ and WRITE sides of the SAME
mechanism is correct, because both call sites decrement the identical
register under the identical real-hardware rule; only the point in the
instruction's own data flow where that decrement is consumed differs.
This mirrors R0031→R0032's own precedent for postincrement exactly,
confirming the naming-clarity principle discriminates by semantic
role (same mechanism vs. different mechanism), not by call-site
count or direction alone.

## Sec 20.2 — mechanical verification, reapplied

Gate 4 for this Release includes the same grep-based verification
R0035 introduced: confirming `handle_move_b_dn_pd` calls
`predecrement_byte_amount` (not `postincrement_byte_amount`), and that
no cross-mechanism call was introduced by this Release's own write-side
work.

## Sec 20.2 — no other new correctness-critical mechanism

Beyond reapplying the A7 exception to the write-back side, this
Release combines only already-proven pieces: R0022's own
handler-initiated write discipline, R0034's own decrement-before-
access ordering on the write side, and R0028's own two-sided
partial-width write idiom. No new Memory primitive, no new
address-register helper signature change.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 34th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

Memory access continues through the already-existing
`am_memory_write8`/`write16`, both still governed by ADR-0005's
"CPU↔Memory only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Displacement, indexed, absolute, and PC-relative addressing modes;
JMP, JSR; every non-MOVE instruction family's own addressing-mode
support; odd-address checking; cycle-accurate timing.
