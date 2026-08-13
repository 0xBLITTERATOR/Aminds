# Technical Specification — Accuracy Classification
Release: R0059_CPU_Add_Address_Register_Indirect

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0058.

## Selected level: Functional Accuracy

Unchanged from R0003-R0058. R0059 reproduces `ADD.L (An),Dn`'s correct
documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

This is the CPU Architecture milestone's FIRST non-MOVE addressing-
mode instruction, opening the milestone's next phase. It establishes
that MOVE's own already-proven address-computation machinery
(`read_address_register`, `am_memory_read32`) composes cleanly with a
DIFFERENT mnemonic's own already-proven CCR formula (R0010's own
ADD.L genuine V/C/X computation) — a data-flow-level composition
across a MNEMONIC boundary, not merely a direction/size boundary
within one mnemonic the way every MOVE "mirror release" already
demonstrated.

## Sec 20.2 — re-confirmed, not assumed, that the CCR formula
transfers to a Memory-sourced operand

R0010's own V/C/X formula was verified fresh against a full four-
quadrant boundary matrix with the second operand now Memory-sourced,
not assumed to transfer merely because the arithmetic "shouldn't care"
where the operand came from.

## Sec 20.2 — no adjacency hazard, re-confirmed at the new ea-mode
value

ADDA.L's own opmode-111 exclusion (R0010) was re-confirmed to hold
unchanged now that the effective-address mode field is no longer
fixed at Dn-direct alone.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 54th consecutive Release). Memory access
continues through `am_memory_read32`, already existing since R0004.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.L Dn,(An)` (write direction); `ADD.B/W` byte/word waves; every
other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR; odd-address checking; cycle-accurate timing.
