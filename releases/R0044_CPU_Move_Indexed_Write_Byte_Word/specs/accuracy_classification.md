# Technical Specification — Accuracy Classification
Release: R0044_CPU_Move_Indexed_Write_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0043.

## Selected level: Functional Accuracy

Unchanged from R0003-R0043. R0044 reproduces `MOVE.B Dn,(d8,An,Xn)`'s
and `MOVE.W Dn,(d8,An,Xn)`'s correct documented *effect* — not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the full read/write × byte/word/long matrix
for Indexed addressing — the FIFTH addressing-mode mechanism to reach
this state, after plain indirect, postincrement, predecrement, and
Displacement. The CPU Architecture milestone's own MOVE-addressing-
mode work has now proven every mechanism it has attempted through to
full completion, with zero abandoned or partially-implemented
mechanisms.

## Sec 20.2 — "no new mechanism," confirmed twice for the same
mechanism

R0042 confirmed "no new mechanism" for Indexed addressing's own `.L`
write direction. This Release re-confirms the identical finding for
the byte/word write wave, checked against Indexed addressing's own
specific facts (not assumed transitively from R0042's own conclusion,
nor from R0043's own read-direction byte/word conclusion) — both
`am_memory_write8`'s own pre-existence and the absence of any A7
exception were independently reasoned through for this Release's own
Gate 0.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 42nd consecutive Release). Memory access
continues through `am_memory_write8`/`write16`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Absolute short/long; PC-relative (including `(d8,PC,Xn)`); immediate
addressing; JMP, JSR; every non-MOVE instruction family's own
addressing-mode support; odd-address checking; cycle-accurate timing.
