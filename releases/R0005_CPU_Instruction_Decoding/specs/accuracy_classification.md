# Technical Specification — Accuracy Classification
Release: R0005_CPU_Instruction_Decoding

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0004.

## Selected level: Functional Accuracy

Unchanged from R0003/R0004. R0005 reproduces MOVEQ's correct
documented *effect* (register value, CCR bits, PC advance) — not its
real bus-cycle timing (4 clock periods, documented in
`moveq_semantics.md`, not modeled in code).

## Sec 20.3 — unchanged argument, re-verified

"Instruction execution must not advance independently from the global
machine timing model." `am_cpu_execute_instruction` remains
individually, host-test-invoked only — nothing in this Release wires
it into a free-running loop or `am_machine_step` (ADR-0006 stands;
`am_machine.c`/`am_machine.h` git diff verified empty for R0005 too).
The dispatch table introduced by ADR-0007 is an internal decode
mechanism, not a timing or scheduling change, so this argument carries
over unchanged from R0004.

## Sec 20.2 — "status register effects" now proven for a second case

R0004 first stated this clause stops being vacuous once real
instruction execution exists. R0005 is the first Release where it is
tested against Motorola ground truth for an instruction that actually
computes and sets flags (as opposed to NOP, which sets none): N/Z
data-dependent, V/C unconditionally cleared, X explicitly proven
unaffected in both directions (`test_moveq_leaves_x_unaffected_when_set`/
`_when_clear`).

## Sec 20.1 / 20.4 — unchanged

Sec 20.1 (CPU-Memory interaction) satisfied the same way as R0004:
MOVEQ touches no memory at all (register-only), and the opcode fetch
itself continues through `am_memory_read16`, ADR-0005's scope
unchanged. Sec 20.4 (bus ownership/DMA/chipset priority) remains
not-yet-applicable — no DMA/Chipset content exists to contend with the
CPU.

## What remains deferred

MOVEQ's real 4-clock-period bus timing; `AM_CPU_SR_X` and any
instruction that reads/writes it; odd-`pc` Address Error checking
(unchanged posture from R0003/R0004); any memory-addressing-mode
instruction (MOVEQ is architecturally register-only, so this Release
introduces no new memory-access shape beyond the existing opcode
fetch).
