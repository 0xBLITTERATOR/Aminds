# Technical Specification — Accuracy Classification
Release: R0071_CPU_Add_Displacement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0070.

## Selected level: Functional Accuracy

Unchanged from R0003-R0070. R0071 reproduces `ADD.B/W (d16,An),Dn`/
`Dn,(d16,An)`'s correct documented *effect* (narrow read or read-
modify-write with an extension-word-derived effective address) — not
real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Confirms, for the first time at narrower widths, that Displacement's
own "no auto-modify side effect at all" property means neither A7
byte-size exception (postincrement or predecrement) applies here —
distinct from R0065's/R0068's own re-confirmations, which DID find the
exceptions transfer to ADD.

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Displacement mechanism is now fully complete at all three
sizes, both directions — the FOURTH ADD addressing-mode mechanism to
reach full completion (after plain Address Register Indirect,
Postincrement, and Predecrement).

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 69th consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`/
`write8`/`write16`, all already existing since R0027/R0028. Sec 20.4
remains not-yet-applicable.

## What remains deferred

Every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR; odd-address checking; cycle-accurate timing.
