# Technical Specification — Accuracy Classification
Release: R0079_CPU_Add_Absolute_Long_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0078.

## Selected level: Functional Accuracy

Unchanged from R0003-R0078. R0079 reproduces `ADD.L Dn,(xxx).L`'s
correct documented *effect* (32-bit direct-address read-modify-write)
— not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Closes ADD's own Absolute Long mechanism completely at `.L` size, both
directions — the SEVENTH ADD addressing-mode mechanism to reach that
state. Re-confirms, rather than assumes, that ADD's own MASK shape
stays identical between read and write direction at a SECOND mode-111
sub-form, and that the write direction's own fallible-operation count
(three) is a fact of ADD's own read-modify-write semantics, not
inherited from MOVE's own two-operation Absolute Long write.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 78th consecutive Release count reached this
Release). Memory access continues through `am_memory_read32`/`write32`,
already existing since R0008/R0009. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.B/W (xxx).L,Dn` / `Dn,(xxx).L` (byte/word absolute-long waves,
pending confirmation of whether this is even a meaningfully distinct
wave); PC-relative displacement/indexed, immediate (the remaining
mode-111 sub-forms); every other addressing mode for ADD; SUB/CMP/AND/
OR/EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR; odd-address checking;
cycle-accurate timing.
