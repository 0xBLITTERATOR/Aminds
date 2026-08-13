# Technical Specification — Accuracy Classification
Release: R0052_CPU_Move_Absolute_Long_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0051.

## Selected level: Functional Accuracy

Unchanged from R0003-R0051. R0052 reproduces `MOVE.B/W Dn,(xxx).L`'s
correct documented *effect* at both byte and word sizes on the write
side — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes the FULL read/write x byte/word/long matrix for Absolute
Long addressing — the SEVENTH addressing-mode mechanism in this
project to reach that state, and the second (after Absolute Short)
whose own matrix required zero register reads across all six of its
own cells.

## Sec 20.2 — seven-sibling non-collision proof, now confirmed on
both directions

R0051 completed the project's first seven-sibling non-collision proof
on the READ side. This Release completes the analogous proof on the
WRITE side — confirming the seven-sibling pattern generalizes to both
directions of Absolute Long addressing, mirroring what R0049/R0050
already established for the simpler six-sibling case at `.L` size.

## Sec 20.2 — A7 aliasing: not applicable by construction

Same reasoning as R0049-R0051 — no register operand contributes to the
address at all, on either side of this instruction.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 47th consecutive Release). Memory access
continues through `am_memory_read32`/`write8`/`write16`, all already
existing. Sec 20.4 remains not-yet-applicable.

## What remains deferred

PC-relative displacement and indexed forms; immediate addressing;
JMP, JSR; every non-MOVE instruction family's own addressing-mode
support; odd-address checking; cycle-accurate timing.
