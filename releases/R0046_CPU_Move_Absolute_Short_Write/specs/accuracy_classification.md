# Technical Specification — Accuracy Classification
Release: R0046_CPU_Move_Absolute_Short_Write

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0045.

## Selected level: Functional Accuracy

Unchanged from R0003-R0045. R0046 reproduces `MOVE.L Dn,(xxx).W`'s
correct documented *effect*, including the real sign-extension of the
16-bit absolute address to 32 bits on the write side - not real
bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

Completes the `.L`-size read/write pair for Absolute Short addressing
(R0045 read, R0046 write) - the sixth addressing-mode mechanism to
reach this state for at least one size. The first WRITE-direction
handler in the project with zero register reads for its own address
computation on either side of the instruction.

## Sec 20.2 — a third distinct MASK shape, named explicitly

R0045 introduced the project's second MASK shape (fixed sub-mode
selector where a register field used to be wildcarded). This Release
introduces a third: `0xFFF8`, the widest fixed mask in the project so
far - only the source register (3 bits) is wildcarded, since the
destination (Absolute Short) has no register operand of any kind to
vary. This is distinguished explicitly from R0045's own `0xF1FF`
shape: R0045 wildcarded a destination REGISTER field while fixing a
source sub-mode selector; R0046 fixes BOTH the destination's own
"register" and mode fields while wildcarding a source REGISTER field -
the inverse arrangement, not a repeat.

## Sec 20.2 — sign-extension re-verified, not merely inherited

The directed-failure proof of sign-extension is re-run fresh on the
write side, rather than assumed to transfer from R0045's own read-side
finding without a dedicated test.

## Sec 20.2 — A7 aliasing: not applicable by construction

Same reasoning as R0045 - no register operand contributes to the
address at all, on either side of this instruction.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 41st consecutive Release). Memory access
continues through `am_memory_read16`/`write32`, both already existing.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`MOVE.B/W (xxx).W,Dn`/`Dn,(xxx).W` (byte/word waves, both directions);
Absolute Long; PC-relative displacement and indexed forms; immediate
addressing; JMP, JSR; every non-MOVE instruction family's own
addressing-mode support; odd-address checking; cycle-accurate timing.
