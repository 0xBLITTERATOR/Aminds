# Technical Specification — Accuracy Classification
Release: R0072_CPU_Add_Indexed

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0071.

## Selected level: Functional Accuracy

Unchanged from R0003-R0071. R0072 reproduces `ADD.L (d8,An,Xn),Dn`'s
correct documented *effect* (brief-extension-word decode, three-term
effective-address sum) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own FIFTH addressing-mode mechanism, Indexed, reusing
`read_address_register` (R0025) and MOVE's own R0041 brief-extension-
word decode unchanged — confirming `read_address_register` generalizes
to a SECOND register role within the same handler (base AND index),
not just a new addressing mode.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 70th consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`,
both already existing since R0004/R0008. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`ADD.L Dn,(d8,An,Xn)` (write-direction mirror); ADD's own byte/word
indexed waves; every other addressing mode for ADD; SUB/CMP/AND/OR/
EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR; odd-address checking;
cycle-accurate timing.
