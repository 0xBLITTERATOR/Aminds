# Technical Specification — Accuracy Classification
Release: R0060_CPU_Add_Address_Register_Indirect_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0059.

## Selected level: Functional Accuracy

Unchanged from R0003-R0059. R0060 reproduces `ADD.L Dn,(An)`'s correct
documented *effect* (the read-modify-write, not just the final
written value) — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

The FIRST read-modify-write instruction in this project's own history.
Confirmed via Musashi's own C decode logic (not just its opcode
table) that ADD's own write direction reads the destination Memory
value, adds Dn, and writes the sum back — genuinely different from
every one of MOVE's own ten write-direction mechanisms, which all
performed a pure overwrite.

## Sec 20.2 — CCR formula re-confirmed with operand roles swapped

R0010's own N/V/C/X/Z formulas were re-verified (full four-quadrant
boundary matrix) to produce identical results with the Memory-read
value now playing the "dst" role instead of the "src" role — the
formula itself is unaffected by which operand plays which role.

## Sec 20.2 — a genuinely new failure-mode shape, documented not
assumed

Two fallible Memory operations at the SAME address (read then write)
is a new shape relative to every prior two-fallible-operation MOVE
handler (which always targeted two DIFFERENT addresses). In this
project's own flat Memory model, the shared bounds check means a
successful read guarantees a successful write at that same address —
documented explicitly via a dedicated test, not silently assumed.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 55th consecutive Release). Memory access
continues through `am_memory_read32`/`am_memory_write32`, both already
existing since R0004. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.B/W` byte/word waves; every other addressing mode for ADD;
SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
