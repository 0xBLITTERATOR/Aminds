# Technical Specification — Accuracy Classification
Release: R0075_CPU_Add_Absolute_Short

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0074.

## Selected level: Functional Accuracy

Unchanged from R0003-R0074. R0075 reproduces `ADD.L (xxx).W,Dn`'s
correct documented *effect* (sign-extended absolute-address addition,
two-step Memory read) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own SIXTH addressing-mode mechanism, Absolute Short —
the FIRST ADD mechanism living in MC68000 addressing mode 111, whose
own low 3 bits are a fixed sub-mode selector rather than a wildcarded
register. Reuses MOVE's own R0045 sign-extended-extension-word-IS-the-
address formula unchanged, with no base register read at all.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 74th consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`,
both already existing since R0004/R0008. Sec 20.4 remains
not-yet-applicable.

## What remains deferred

`ADD.L Dn,(xxx).W` (write-direction mirror); ADD's own byte/word
absolute-short waves; absolute long, PC-relative, immediate (the
remaining mode-111 sub-forms); every other addressing mode for ADD;
SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
