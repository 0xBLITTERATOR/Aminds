# Technical Specification — Accuracy Classification
Release: R0069_CPU_Add_Displacement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0068.

## Selected level: Functional Accuracy

Unchanged from R0003-R0068. R0069 reproduces `ADD.L (d16,An),Dn`'s
correct documented *effect* (sign-extended displacement addition,
two-step Memory read) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own FOURTH addressing-mode mechanism, Displacement —
the first ADD mechanism with an extension word, meaning `pc` now
advances by 4 instead of 2, and two sequential fallible Memory
operations are relevant even for the read direction. Reuses
`read_address_register` (R0025) and MOVE's own R0037 extension-word-
plus-effective-address formula unchanged.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 66th consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`,
both already existing since R0004/R0008. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`ADD.L Dn,(d16,An)` (write-direction mirror); ADD's own byte/word
displacement waves; every other addressing mode for ADD; SUB/CMP/AND/
OR/EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR; odd-address checking;
cycle-accurate timing.
