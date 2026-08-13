# Technical Specification — Accuracy Classification
Release: R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0061.

## Selected level: Functional Accuracy

Unchanged from R0003-R0061. R0062 reproduces `ADD.B/W Dn,(An)`'s
correct documented *effect* (the read-modify-write) at both byte and
word sizes — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes ADD's own plain Address Register Indirect matrix — all
three sizes, both directions — the FIRST ADD addressing-mode
mechanism to reach that state.

## Sec 20.2 — read-modify-write re-confirmed at narrower widths

Musashi's own C decode logic confirms both byte and word write forms
use direct narrow read/write pairs at the effective address, not a
wider operation masked down — re-verified fresh, not assumed to
transfer from R0060's own `.L`-size finding merely because the
mechanism is unchanged.

## Sec 20.2 — CCR formula re-confirmed with operand roles swapped at
narrower widths

R0013's own byte/word ADD formula was re-verified (full four-quadrant
boundary matrix per size) to produce identical results with the
Memory-read value now playing the "dst" role.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 57th consecutive Release). Memory access
continues through `am_memory_read8`/`write8`/`read16`/`write16`, all
already existing since R0028. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR; odd-address checking; cycle-accurate timing.
