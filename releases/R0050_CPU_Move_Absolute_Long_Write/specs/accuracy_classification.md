# Technical Specification — Accuracy Classification
Release: R0050_CPU_Move_Absolute_Long_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0049.

## Selected level: Functional Accuracy

Unchanged from R0003-R0049. R0050 reproduces `MOVE.L Dn,(xxx).L`'s
correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes the `.L`-size read/write pair for Absolute Long addressing
(R0049 read, R0050 write) — the seventh addressing-mode mechanism to
reach this state for at least one size. The first WRITE-direction
handler in the project to reuse a single `am_memory_read32` call for
its own address computation, with zero register reads on either side.

## Sec 20.2 — the project's first six-sibling non-collision proof on
the WRITE side

R0049 completed the first six-sibling proof on the READ side. This
Release completes the analogous proof on the WRITE side (the five
`.L`-write mode-010-through-110 rows plus Absolute Short's own real
mode-111/register-000 write row, R0046) — confirming the six-sibling
pattern generalizes to both directions, not just the read side.

## Sec 20.2 — no sign-extension re-verified, not merely inherited

The positive-confirmation test proving the absence of sign-extension
is re-run fresh on the write side, rather than assumed to transfer
from R0049's own read-side finding without a dedicated test.

## Sec 20.2 — A7 aliasing: not applicable by construction

Same reasoning as R0049 — no register operand contributes to the
address at all, on either side of this instruction.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 45th consecutive Release). Memory access
continues through `am_memory_read32`/`write32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

Absolute Long's own byte/word waves (both directions); PC-relative
displacement and indexed forms; immediate addressing; JMP, JSR; every
non-MOVE instruction family's own addressing-mode support;
odd-address checking; cycle-accurate timing.
