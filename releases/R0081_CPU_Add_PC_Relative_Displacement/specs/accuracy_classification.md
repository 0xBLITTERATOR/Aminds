# Technical Specification — Accuracy Classification
Release: R0081_CPU_Add_PC_Relative_Displacement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0080.

## Selected level: Functional Accuracy

Unchanged from R0003-R0080. R0081 reproduces `ADD.L (d16,PC),Dn`'s
correct documented *effect* (PC-relative address computation, two-step
Memory read) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own EIGHTH addressing-mode mechanism, PC-Relative
Displacement — the FIRST ADD mechanism whose base is the program
counter itself rather than an entry in the A0-A7 file, and the FIRST
ADD addressing-mode mechanism confirmed to have NO write direction on
real hardware. Reuses MOVE's own R0053 finding (base = `pc+2`, no
write direction exists) unchanged.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 80th consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`,
both already existing. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.B/W (d16,PC),Dn` (byte/word waves); `ADD.L (d8,PC,Xn),Dn`
(PC-relative Indexed); Immediate addressing; every other addressing
mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
