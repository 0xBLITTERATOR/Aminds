# Technical Specification — Accuracy Classification
Release: R0242_CPU_Pea

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0241.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0242 reproduces `PEA <ea>`'s
correct documented *effect* — a computed address pushed onto A7's own
current stack, no CCR effect — across all seven valid addressing
submodes.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Seven new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.2 — a genuinely new failure class, and a genuinely composed mechanism

**PEA is the union of two already-proven mechanisms** — LEA's own
R0241 address computation and BSR's own R0022 push discipline — with
zero modification to either formula, re-confirmed by direct
side-by-side comparison against both source handlers rather than
assumed to compose correctly merely because each half works in
isolation.

**A genuinely new failure class re-confirmed with a dedicated test,
not assumed from LEA's own posture**: PEA's own destination write can
fail (an out-of-range new stack address), unlike every LEA submode
(including LEA's own AI submode, which has NO fallible operation at
all). This is the first instruction whose OWN implicit-destination
write can fail independently of its own source address computation.

**`PEA (A7)` proven correct when source and destination are the SAME
register** — a dedicated test confirms the source read (A7's own old
value) happens independently of, and before, the destination's own
decrement, ruling out an implementation that might accidentally
compute the pushed value AFTER decrementing A7 (which would push the
WRONG, already-decremented value).

**Zero test-authoring bugs, continuing the discipline established at
R0234 onward** — every test address was pre-planned into a sequential
range, with the stack pointer itself deliberately kept in its own
separate range from every opcode/extension-word address, before any
test was written.

## Sec 20.1 / 20.4 — unchanged

PEA's own extension-word reads and its own push write go through
`am_memory_read16`/`am_memory_read32`/`am_memory_write32`, ADR-0005's
"CPU↔Memory only" scope unchanged. Sec 20.4 remains not-yet-applicable.

## What remains deferred

Every other `0100`-prefixed instruction (NEGX, CLR, NEG, NOT, TST,
JSR, JMP, MOVEM, LINK, UNLK, TRAP, RTS, RTE, CHK).
