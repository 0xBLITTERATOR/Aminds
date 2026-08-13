# Technical Specification — Accuracy Classification
Release: R0076_CPU_Add_Absolute_Short_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0075.

## Selected level: Functional Accuracy

Unchanged from R0003-R0075. R0076 reproduces `ADD.L Dn,(xxx).W`'s
correct documented *effect* (sign-extended absolute-address
read-modify-write) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Closes ADD's own Absolute Short mechanism completely at `.L` size,
both directions — the SIXTH ADD addressing-mode mechanism to reach
that state. Re-confirms, rather than assumes, that ADD's own MASK
shape stays identical between read and write direction (`0xF1FF` both
ways), genuinely different from MOVE's own write-direction shape
(which needed a different mask because of MOVE's own two-independent-
addressing-field opcode format).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 75th consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`/
`write32`, all already existing since R0004/R0008/R0009. Sec 20.4
remains not-yet-applicable.

## What remains deferred

`ADD.B/W (xxx).W,Dn` / `Dn,(xxx).W` (byte/word absolute-short waves);
absolute long, PC-relative, immediate (the remaining mode-111
sub-forms); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's
own `<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR; odd-address checking; cycle-
accurate timing.
