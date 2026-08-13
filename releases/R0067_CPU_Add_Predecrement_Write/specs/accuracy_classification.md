# Technical Specification — Accuracy Classification
Release: R0067_CPU_Add_Predecrement_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0066.

## Selected level: Functional Accuracy

Unchanged from R0003-R0066. R0067 reproduces `ADD.L Dn,-(An)`'s
correct documented *effect* (decrement-before-access, read-modify-
write) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Combines R0060's own read-modify-write shape with R0066's own
decrement-before-access ordering for the first time — confirming the
two mechanisms compose cleanly without any new machinery, consistent
with this project's own established convention (address-register
mutation deferred until the relevant Memory operation succeeds).

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Predecrement mechanism is now fully complete at `.L` size,
both directions — the THIRD ADD addressing-mode mechanism to reach
full completion (after plain Address Register Indirect and
Postincrement).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 63rd consecutive Release count reached this
Release). Memory access continues through `am_memory_read32`/
`am_memory_write32`, both already existing since R0004. Sec 20.4
remains not-yet-applicable.

## What remains deferred

`ADD.B/W` predecrement byte/word waves; every other addressing mode
for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
