# Technical Specification — Accuracy Classification
Release: R0073_CPU_Add_Indexed_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0072.

## Selected level: Functional Accuracy

Unchanged from R0003-R0072. R0073 reproduces `ADD.L Dn,(d8,An,Xn)`'s
correct documented *effect* (brief-extension-word-derived read-modify-
write) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Combines R0060's own read-modify-write shape with R0072's own
brief-extension-word-first ordering for the first time — introducing
THREE fallible Memory operations in a single ADD handler for the
Indexed mechanism, mirroring R0070's own Displacement-write finding
structurally.

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Indexed mechanism is now fully complete at `.L` size, both
directions — the FIFTH ADD addressing-mode mechanism to reach full
completion (after plain Address Register Indirect, Postincrement,
Predecrement, and Displacement).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 71st consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`/
`write32`, all already existing since R0004/R0008. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`ADD.B/W (d8,An,Xn)` byte/word waves; every other addressing mode for
ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
