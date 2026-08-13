# Technical Specification — Accuracy Classification
Release: R0077_CPU_Add_Absolute_Short_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0076.

## Selected level: Functional Accuracy

Unchanged from R0003-R0076. R0077 reproduces `ADD.B/W (xxx).W,Dn`'s
and `Dn,(xxx).W`'s correct documented *effect* at narrow widths — not
real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Closes ADD's own Absolute Short mechanism completely — all three
sizes, both directions — the SIXTH ADD addressing-mode mechanism to
reach that state at every size it supports. Re-confirms, explicitly
rather than by silent omission, that Absolute Short's own defining
fact (no register operand whatsoever) holds identically at narrower
sizes too.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 76th consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`/
`write8`/`write16`, all already existing since R0004/R0008/R0009/
R0027. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Absolute long, PC-relative displacement/indexed, immediate (the
remaining four mode-111 sub-forms); every other addressing mode for
ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
