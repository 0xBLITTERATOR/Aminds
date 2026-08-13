# Technical Specification — Accuracy Classification
Release: R0074_CPU_Add_Indexed_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0073.

## Selected level: Functional Accuracy

Unchanged from R0003-R0073. R0074 reproduces `ADD.B/W (d8,An,Xn),Dn`/
`Dn,(d8,An,Xn)`'s correct documented *effect* (narrow read or read-
modify-write with a three-term-sum effective address) — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

Confirms, for the first time at narrower widths, that Indexed's own
"no auto-modify side effect at all" property means neither A7
byte-size exception applies here, for either the base or index
register — distinct from R0065's/R0068's own re-confirmations, which
DID find the exceptions transfer to ADD.

## Sec 20.2 — MILESTONE THIS RELEASE COMPLETES

ADD's own Indexed mechanism is now fully complete at all three sizes,
both directions — the FIFTH ADD addressing-mode mechanism to reach
full completion at every size it supports, closing ADD's own
addressing-mode surface HALFWAY (five of ten total mechanisms) at
every size each supports.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 73rd consecutive Release count reached this
Release). Memory access continues through `am_memory_read8`/`read16`/
`write8`/`write16`, all already existing since R0027/R0028. Sec 20.4
remains not-yet-applicable.

## What remains deferred

Absolute short/long; PC-relative (read-only); immediate (read-only);
SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR;
odd-address checking; cycle-accurate timing.
