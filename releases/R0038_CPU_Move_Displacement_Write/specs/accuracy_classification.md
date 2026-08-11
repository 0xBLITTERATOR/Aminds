# Technical Specification — Accuracy Classification
Release: R0038_CPU_Move_Displacement_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0037.

## Selected level: Functional Accuracy

Unchanged from R0003-R0037. R0038 reproduces `MOVE.L Dn,(d16,An)`'s
correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This Release completes the `.L`-size read/write pair for Displacement
addressing (R0037 read, R0038 write), the same shape every prior
addressing mechanism's own first two Releases established (R0025/
R0026, R0029/R0030, R0033/R0034).

## Sec 20.2 — reuse confirmed correct, mirroring R0037's own pieces

`handle_move_l_dn_di` reuses `read_address_register` (unchanged,
reading the DESTINATION address this time) and the sign-extension/
widen-add-truncate arithmetic R0037 already established, combined with
R0026's own write-path discipline. No new helper, no new Memory
primitive. This is the fourth Release in this project confirming "no
new mechanism" for a write-direction release (after R0026, R0030,
R0034).

## Sec 20.2 — the dest-mode-step arithmetic distinction, caught and
corrected before it became a bug

Gate 0 initially attempted the same `*8` step-size algebra R0037's own
SOURCE-mode substitution used, which would have produced an incorrect
match value (`0x2098` instead of the correct `0x2140`). Re-deriving
from the bit-layout directly (destination mode occupies bits 8-6, one
step = `2^6 = 0x40`, not bits 5-3's own `2^3 = 0x8`) caught this before
any code was written, and the corrected value was independently
confirmed against Musashi's own raw table. Worth recording explicitly:
MASK-derivation discipline (R0023) generalizes to MATCH-derivation too
— re-derive step sizes from the actual bit position of the field being
varied, never reuse a step size from a different field's own algebra.

## Sec 20.2 — two-step fallible operation, second step now a write

Extending R0037's own two-sequential-fallible-operation discovery: this
Release's second step is a WRITE, not a READ, requiring both `cpu` AND
`memory` to be confirmed unmodified on that failure path (not just
`cpu`), reapplying R0026's own write-failure atomicity check jointly
with R0037's own extension-word-already-read-but-pc-not-advanced check.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 36th consecutive Release). Memory access
continues through `am_memory_read16`/`write32`, both already existing,
both still governed by ADR-0005. Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W (d16,An),Dn / Dn,(d16,An) (byte/word second wave, both
directions); Indexed, absolute, PC-relative, and immediate addressing
modes; JMP, JSR; every non-MOVE instruction family's own addressing-
mode support; odd-address checking; cycle-accurate timing.
