# Technical Specification — Accuracy Classification
Release: R0061_CPU_Add_Address_Register_Indirect_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0060.

## Selected level: Functional Accuracy

Unchanged from R0003-R0060. R0061 reproduces `ADD.B/W (An),Dn`'s
correct documented *effect* at both byte and word sizes — not real
bus-cycle timing.

## Sec 20.2 — re-confirmed, not assumed, that no new mechanism is
needed

Checked the actual facts for ADD's own byte/word wave specifically
(am_memory_read8/read16 already exist; no A7 exception at Address
Register Indirect for any mnemonic) rather than pattern-matching a
same-shaped precedent. Also confirmed via Musashi's own C decode
logic that the byte/word forms use a genuine narrow read, not a wider
read masked down.

## Sec 20.2 — CCR formula re-confirmed at narrower widths

R0013's own byte/word ADD formula (computed at the narrower width) is
confirmed to compose correctly with a Memory-sourced operand, via a
full four-quadrant boundary matrix per size.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 56th consecutive Release). Memory access
continues through `am_memory_read8`/`read16`, both already existing
since R0027. Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.B/W Dn,(An)` (write direction); every other addressing mode for
ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
