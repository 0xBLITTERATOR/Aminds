# Technical Specification — Accuracy Classification
Release: R0070_CPU_Add_Displacement_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0069.

## Selected level: Functional Accuracy

Unchanged from R0003-R0069. R0070 reproduces `ADD.L Dn,(d16,An)`'s
correct documented *effect* (extension-word-derived read-modify-write)
— not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Combines R0060's own read-modify-write shape with R0069's own
extension-word-first ordering for the first time — introducing THREE
fallible Memory operations in a single ADD handler for the first time
(extension-word read, destination read, destination write).

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Displacement mechanism is now fully complete at `.L` size,
both directions — the FOURTH ADD addressing-mode mechanism to reach
full completion (after plain Address Register Indirect, Postincrement,
and Predecrement).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 67th consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`/
`write32`, all already existing since R0004/R0008. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`ADD.B/W (d16,An)` byte/word waves; every other addressing mode for
ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
