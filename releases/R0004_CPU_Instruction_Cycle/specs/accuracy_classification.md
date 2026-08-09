# Technical Specification — Accuracy Classification
Release: R0004_CPU_Instruction_Cycle

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confront Sec 20.3 directly now that real instruction
execution exists for the first time.

## Selected level: Functional Accuracy

R0004 reproduces NOP's correct documented *effect* — no register/
flag/memory change, PC advances past exactly one opcode word — not its
real bus-cycle timing (see `nop_semantics.md`: 4 clock periods
documented, not modeled).

## Confronting Sec 20.3 directly

Manifest Sec 20.3: "Instruction execution must not advance
independently from the global machine timing model."

R0003 satisfied this vacuously — no instruction execution existed at
all, so there was nothing to be out of step with anything. R0004
introduces real instruction execution for the first time, so this
section is now live and must be actively satisfied, not sidestepped.

It is satisfied because `am_cpu_execute_instruction` (per ADR-0006) is
exposed only as a discrete, individually-invoked, host-test-driven
primitive. It is never embedded in any free-running loop, timer, or
`am_machine_step` wiring that would advance it repeatedly under its
own schedule. Each call is a single, externally triggered event with
no autonomous pacing of its own — there is no independent execution
cadence to compare against "the global machine timing model," because
no such cadence exists. This differs from the real risk Sec 20.3
guards against: a background thread or timer silently free-running the
CPU ahead of Memory/Chipset/DMA state, which this Release categorically
does not do.

## Other CPU Architecture Principles

- **Sec 20.1** ("CPU is not treated as an isolated software
  interpreter... interaction with memory is part of the machine
  model"): satisfied narrowly, same posture as R0003/ADR-0005 — the
  opcode fetch goes through Memory's own owned accessor
  (`am_memory_read16`), never touching `memory->data` directly, and
  does not introduce a second caller of Memory (ADR-0005's "CPU↔Memory
  only" scope remains intact).
- **Sec 20.4** (bus ownership, DMA stealing, chipset priority): still
  not-yet-applicable, same reason as R0003 — no DMA/Chipset content
  exists to contend with the CPU for the bus.
- **Sec 20.2** ("Instruction Accuracy" — opcode semantics, register
  behavior, exception handling, addressing modes, validated against
  Motorola documentation and deterministic test cases): satisfied for
  the one instruction this Release decodes — see `nop_semantics.md`
  for the documented ground truth and
  `tests/machine/test_cpu_instruction_cycle.c` for the deterministic
  test cases validating it.

## What remains deferred

- NOP's real 4-clock-period bus timing.
- CCR bit masks and any flag-affecting instruction (NOP affects none).
- Any interaction with interrupts — none exist.
- Odd-`pc` Address Error checking (`cpu_instruction_cycle.md`, "Known
  Architectural Gaps").
