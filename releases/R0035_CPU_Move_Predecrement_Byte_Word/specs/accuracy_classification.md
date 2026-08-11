# Technical Specification — Accuracy Classification
Release: R0035_CPU_Move_Predecrement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0034.

## Selected level: Functional Accuracy

Unchanged from R0003-R0034. R0035 reproduces `MOVE.B -(An),Dn`'s and
`MOVE.W -(An),Dn`'s correct documented *effect*, including the real A7
byte-size predecrement exception - not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

The A7 byte-size predecrement exception is the mirror image of R0031's
own postincrement exception, closed here with the same rigor. The risk
examined explicitly: implementing the exception by literally reusing
R0031's own `postincrement_byte_amount` (numerically correct, since
both compute an identical magnitude) would have been a genuine
"no magic" violation per Manifest Sec 4.2 - a reader encountering
`postincrement_byte_amount` called from `handle_move_b_pd_dn` would
reasonably suspect a copy-paste bug, even though the value happens to
be right. `predecrement_byte_amount` was deliberately written as its
own, separate, one-line function specifically to avoid this - a
concrete instance of R0033's own "naming-clarity-over-value-reuse"
precedent being honored, not just stated.

## Sec 20.2 — the same contrast-based test discipline, reapplied

`predecrement_byte_amount`'s own scoping (ONLY byte size, ONLY
register 7) is verified the same way R0031's own postincrement
exception was: by direct CONTRAST within the same suite (A7's own -2
next to a non-A7 register's own -1, and word-size A7 confirmed to be
the SAME -2 any other register gets at that width) - not merely
asserting the A7 case in isolation.

## Sec 20.2 — no other new correctness-critical mechanism

Beyond the A7 exception itself, this Release combines only already-
proven pieces: R0033's own decrement-before-access read-path
discipline and R0027's own two-sided partial-width write idiom. No new
Memory primitive, no new address-register helper signature change.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 33rd consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

Memory access continues through the already-existing
`am_memory_read8`/`read16`, both still governed by ADR-0005's
"CPU↔Memory only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W Dn,-(An) (write direction - the SAME A7 exception applies on
write-back, not yet implemented); displacement, indexed, absolute, and
PC-relative addressing modes; JMP, JSR; odd-address checking;
cycle-accurate timing.
