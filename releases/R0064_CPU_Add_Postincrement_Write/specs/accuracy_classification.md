# Technical Specification — Accuracy Classification
Release: R0064_CPU_Add_Postincrement_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0063.

## Selected level: Functional Accuracy

Unchanged from R0003-R0063. R0064 reproduces `ADD.L Dn,(An)+`'s
correct documented *effect* (read-modify-write plus postincrement) —
not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Combines R0060's own read-modify-write shape with R0063's own
postincrement-on-success ordering for the first time — confirming the
two mechanisms compose cleanly without any new machinery, per this
project's own established convention (address-register mutation
deferred until the relevant Memory operation succeeds).

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Postincrement matrix is now fully complete at `.L` size,
both directions — the SECOND ADD addressing-mode mechanism to reach
full completion at `.L` size (after plain Address Register Indirect,
R0059-R0062).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 59th consecutive Release). Memory access
continues through `am_memory_read32`/`am_memory_write32`, both already
existing since R0004. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.B/W` postincrement byte/word waves; every other addressing mode
for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
