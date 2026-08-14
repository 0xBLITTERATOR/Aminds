# Technical Specification — Accuracy Classification
Release: R0084_CPU_Add_PC_Relative_Indexed_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0083.

## Selected level: Functional Accuracy

Unchanged from R0003-R0083. R0084 reproduces `ADD.B/W (d8,PC,Xn),Dn`'s
correct documented *effect* at narrow widths — not real bus-cycle
timing.

## Sec 20.2 — the highest-value fact this Release establishes

Closes ADD's own PC-Relative Indexed mechanism completely — all three
sizes, its own ONLY direction — the NINTH ADD addressing-mode
mechanism to reach full completion. Confirms this byte/word wave adds
only TWO rows (not the usual four), the SAME structural consequence
already established at R0082 for a different no-write-direction
mechanism (PC-relative Displacement) — generalizing, not coincidental.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 83rd consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`,
both already existing. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Immediate addressing (the final remaining ADD addressing-mode
sub-form); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's
own `<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR; odd-address checking; cycle-
accurate timing.
