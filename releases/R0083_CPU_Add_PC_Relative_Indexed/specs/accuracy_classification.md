# Technical Specification — Accuracy Classification
Release: R0083_CPU_Add_PC_Relative_Indexed

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0082.

## Selected level: Functional Accuracy

Unchanged from R0003-R0082. R0083 reproduces `ADD.L (d8,PC,Xn),Dn`'s
correct documented *effect* (PC-relative-plus-index address
computation, two-step Memory read) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Introduces ADD's own NINTH addressing-mode mechanism, PC-Relative
Indexed — the FIRST ADD mechanism to combine "no register base" with
"a real register index" in one handler, and the SECOND ADD
addressing-mode mechanism confirmed to have NO write direction on real
hardware. Reuses MOVE's own R0055 finding (base = `pc+2`, index decode
identical to R0072's own, no write direction exists) unchanged.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 82nd consecutive Release count reached this
Release). Memory access continues through `am_memory_read16`/`read32`,
both already existing. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.B/W (d8,PC,Xn),Dn` (byte/word waves); Immediate addressing (the
final remaining ADD addressing-mode sub-form); every other addressing
mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
