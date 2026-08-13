# Technical Specification — Accuracy Classification
Release: R0078_CPU_Add_Absolute_Long

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0077.

## Selected level: Functional Accuracy

Unchanged from R0003-R0077. R0078 reproduces `ADD.L (xxx).L,Dn`'s
correct documented *effect* (32-bit direct-address addition, two-step
Memory read) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own SEVENTH addressing-mode mechanism, Absolute
Long — the SECOND ADD mechanism living in MC68000 addressing mode 111
(after Absolute Short). Reuses MOVE's own R0049 single-32-bit-read
formula unchanged, confirming the read direction needs only TWO
fallible Memory operations, not three — a Gate-0 correction to an
earlier speculation recorded in `CPU_MILESTONE_STATE.md`.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 77th consecutive Release count reached this
Release). Memory access continues through `am_memory_read32`, already
existing since R0008. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.L Dn,(xxx).L` (write-direction mirror); ADD's own byte/word
absolute-long waves; PC-relative displacement/indexed, immediate (the
remaining mode-111 sub-forms); every other addressing mode for ADD;
SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
