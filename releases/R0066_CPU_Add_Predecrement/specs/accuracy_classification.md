# Technical Specification — Accuracy Classification
Release: R0066_CPU_Add_Predecrement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0065.

## Selected level: Functional Accuracy

Unchanged from R0003-R0065. R0066 reproduces `ADD.L -(An),Dn`'s
correct documented *effect* (decrement-before-access, then a plain
read composed with ADD's own CCR formula) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own THIRD addressing-mode mechanism, Predecrement,
reusing `read_address_register`/`write_address_register` (R0025/R0029)
unchanged at a genuinely new addressing mode — confirming these
helpers generalize across addressing modes, not just across the
MOVE-to-ADD mnemonic boundary. Also corrects an unverified assumption
about predecrement's own failure invariant, caught during this
Release's own Gate 0 by direct inspection of MOVE's own handler before
implementation began.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 62nd consecutive Release count reached this
Release). Memory access continues through `am_memory_read32`, already
existing since R0004. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.L Dn,-(An)` (the write-direction mirror); ADD's own byte/word
predecrement waves; every other addressing mode for ADD; SUB/CMP/AND/
OR/EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR; odd-address checking;
cycle-accurate timing.
