# Technical Specification — Accuracy Classification
Release: R0065_CPU_Add_Postincrement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0064.

## Selected level: Functional Accuracy

Unchanged from R0003-R0064. R0065 reproduces `ADD.B/W (An)+,Dn`/
`Dn,(An)+`'s correct documented *effect* (narrow read or read-modify-
write plus a correctly A7-aware postincrement) — not real bus-cycle
timing.

## Sec 20.2 — the highest-value fact this Release establishes

Re-confirms, for ADD for the first time, that MOVE's own R0031/R0032
A7 byte-size postincrement exception (advance by 2, not 1, to keep the
stack pointer word-aligned) transfers unchanged across the mnemonic
boundary — for BOTH the pure-read and the read-modify-write direction,
the latter being the first read-modify-write handler in the project to
need this exception.

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Postincrement mechanism is now fully complete at all three
sizes, both directions — the SECOND ADD addressing-mode mechanism to
reach full completion (after plain Address Register Indirect,
R0059-R0062).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 61st consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`/
`write8`/`write16`, all already existing since R0027/R0028. Sec 20.4
remains not-yet-applicable.

## What remains deferred

Every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR; odd-address checking; cycle-accurate timing.
