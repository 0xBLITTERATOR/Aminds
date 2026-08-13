# Technical Specification — Accuracy Classification
Release: R0068_CPU_Add_Predecrement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0067.

## Selected level: Functional Accuracy

Unchanged from R0003-R0067. R0068 reproduces `ADD.B/W -(An),Dn`/
`Dn,-(An)`'s correct documented *effect* (narrow read or read-modify-
write plus a correctly A7-aware predecrement) — not real bus-cycle
timing.

## Sec 20.2 — the highest-value fact this Release establishes

Re-confirms, for ADD for the first time, that MOVE's own R0035 A7
byte-size PREdecrement exception (decrement by 2, not 1, to keep the
stack pointer word-aligned) transfers unchanged across the mnemonic
boundary — for BOTH the pure-read and the read-modify-write direction,
the latter being the first predecrement read-modify-write handler in
the project to need this exception.

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Predecrement mechanism is now fully complete at all three
sizes, both directions — the THIRD ADD addressing-mode mechanism to
reach full completion (after plain Address Register Indirect and
Postincrement).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 65th consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`/
`write8`/`write16`, all already existing since R0027/R0028. Sec 20.4
remains not-yet-applicable.

## What remains deferred

Every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR; odd-address checking; cycle-accurate timing.
