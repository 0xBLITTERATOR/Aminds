# Technical Specification — Accuracy Classification
Release: R0080_CPU_Add_Absolute_Long_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0079.

## Selected level: Functional Accuracy

Unchanged from R0003-R0079. R0080 reproduces `ADD.B/W (xxx).L,Dn`'s
and `Dn,(xxx).L`'s correct documented *effect* at narrow widths — not
real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Closes ADD's own Absolute Long mechanism completely — all three sizes,
both directions — the SEVENTH ADD addressing-mode mechanism to reach
that state at every size it supports. First resolves, via direct
inspection of the cached Musashi opcode-table source rather than
assumption, that byte/word Absolute Long is a genuinely distinct,
legal MC68000 mechanism (not redundant with Absolute Short).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 79th consecutive Release count reached this
Release). Memory access continues through `am_memory_read32`/`read8`/
`read16`/`write8`/`write16`, all already existing. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

PC-relative displacement/indexed, immediate (the remaining mode-111
sub-forms); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's
own `<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR; odd-address checking; cycle-
accurate timing.
