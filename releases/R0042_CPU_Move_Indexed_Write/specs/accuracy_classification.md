# Technical Specification — Accuracy Classification
Release: R0042_CPU_Move_Indexed_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0041.

## Selected level: Functional Accuracy

Unchanged from R0003-R0041. R0042 reproduces `MOVE.L Dn,(d8,An,Xn)`'s
correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the `.L`-size read/write pair for Indexed
addressing (R0041 read, R0042 write), the same shape every prior
addressing mechanism's own first two Releases established.

## Sec 20.2 — direction vs. mechanism complexity, a distinction made
explicit

R0041 introduced substantial new machinery (extension-word sub-field
decoding, three-term address sum, A7-as-index aliasing) because it was
Indexed addressing's own FIRST instruction — establishing the
mechanism. R0042 introduces none of that anew, because the mechanism
itself was already fully solved; only the read/write DIRECTION
differs, and every prior addressing mode in this project has shown
that direction changes alone don't require new mechanism (R0026,
R0030, R0034, R0038, R0040 all confirmed "no new mechanism" for their
own write-direction Release). This Release explicitly names that
distinction rather than leaving it implicit.

## Sec 20.2 — reuse re-verified, not re-derived, for the shared
Gate-0 research

The write-direction MATCH value (`0x2180`) was already independently
derived and cross-checked during R0041's own Gate 0 research (as a
byproduct of confirming the READ direction's own encoding against
Musashi's explicitly-named write-direction row). This Release reused
that finding rather than re-deriving it from scratch, while still
independently re-verifying it before committing to code — the same
"reuse findings, but re-verify before trusting" discipline recorded in
`CPU_MILESTONE_STATE.md`'s own prior "Next Atomic Action" entry.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 40th consecutive Release). Memory access
continues through `am_memory_read16`/`write32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W (d8,An,Xn),Dn / Dn,(d8,An,Xn) (byte/word waves, both
directions); absolute short/long; PC-relative (including
`(d8,PC,Xn)`); immediate addressing; JMP, JSR; every non-MOVE
instruction family's own addressing-mode support; odd-address
checking; cycle-accurate timing.
