# Technical Specification — Accuracy Classification
Release: R0034_CPU_Move_Predecrement_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0033.

## Selected level: Functional Accuracy

Unchanged from R0003-R0033. R0034 reproduces `MOVE.L Dn,-(An)`'s
correct documented *effect*, including its defining decrement-before-
access ordering on the write side - not real bus-cycle timing.

## Sec 20.2 — no new correctness-critical mechanism this Release

Confirmed explicitly (see `specs/move_dn_pd_semantics.md`): this
Release combines R0026's own write-path discipline and R0033's own
decrement-before-access ordering, both already independently
verified, with no new mechanism of its own - the third occurrence of
this "pure combination, no new mechanism" release shape (after R0028
and R0030/R0032), now recurring across all three addressing-mode
mechanisms this project has built so far.

## Sec 20.2 — write-failure atomicity AND non-decrement-on-failure,
jointly verified for predecrement's own write side

R0026 established write-failure atomicity. R0033 established non-
decrement-on-failure (read side). This Release is the first to
require BOTH properties simultaneously on predecrement's own write
failure path - `test_move_l_dn_pd_write_failure_leaves_cpu_and_
memory_completely_unchanged` verifies both via full `memcmp` on both
structures, using the same overflow-wraparound address shape R0033's
own read-side failure test introduced (not merely the simpler too-
high-address shape every plain-indirect and postincrement Release's
own failure test used).

## Sec 20.2 — non-collision with two sibling rows, reapplied

The same property R0033 first proved for the read direction is
reapplied here for the write direction, confirming both R0026's own
and R0030's own real opcodes are unaffected by this Release's own new
row.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 32nd consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

`MOVE.L Dn,-(An)`'s own Memory access continues through the already-
existing `am_memory_write32`, still governed by ADR-0005's "CPU↔Memory
only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W -(An),Dn / Dn,-(An) (including the A7 byte-size -2
exception); displacement, indexed, absolute, and PC-relative
addressing modes; JMP, JSR; odd-address checking; cycle-accurate
timing.
