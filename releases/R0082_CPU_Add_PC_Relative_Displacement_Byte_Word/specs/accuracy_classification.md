# Technical Specification — Accuracy Classification
Release: R0082_CPU_Add_PC_Relative_Displacement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0081.

## Selected level: Functional Accuracy

Unchanged from R0003-R0081. R0082 reproduces `ADD.B/W (d16,PC),Dn`'s
correct documented *effect* at narrow widths — not real bus-cycle
timing.

## Sec 20.2 — the highest-value fact this Release establishes

Closes ADD's own PC-Relative Displacement mechanism completely — all
three sizes, its own ONLY direction — the EIGHTH ADD addressing-mode
mechanism to reach full completion. Confirms this byte/word wave adds
only TWO rows (not the usual four), a direct structural consequence of
R0081's own "no write direction" finding rather than an omission.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 81st consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`,
both already existing. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.L (d8,PC,Xn),Dn` (PC-relative Indexed); Immediate addressing;
every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR; odd-address checking; cycle-accurate timing.
