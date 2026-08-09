# Technical Specification — Accuracy Classification
Release: R0003_CPU_Reset_Sequence

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, rather than leaving it implicit.

## Selected level: Functional Accuracy

R0003 reproduces the RESET sequence's correct *end state* — the exact
SSP, PC and SR values a real MC68000 reaches after RESET — not its
cycle-by-cycle bus behavior while getting there.

## Justification

- **No CCK-based clock exists yet.** The Machine Timing milestone,
  which introduces the Amiga Color Clock as the machine's timing
  reference (Manifest Sec 17.2), comes after CPU Architecture in the
  Roadmap's milestone order. Manifest Sec 20.3 ("Instruction execution
  must not advance independently from the global machine timing
  model") is satisfied vacuously here: there is no instruction
  execution yet for timing to be out of step with. RESET is a one-time
  state transition, not a stream of timed instructions.
- **No bus arbitration exists yet.** Manifest Sec 20.4's bus-ownership
  requirements (DMA stealing, chipset priority, unavailable bus
  cycles) are explicitly deferred via ADR-0005 to the Custom Chipset
  milestone, when DMA/Chipset give bus contention real content. Until
  then there is only one bus actor (the CPU), so contention cannot
  occur.
- **Compatibility requirement:** none yet — no historical software is
  executed by this Release. Functional correctness of the end state is
  sufficient to satisfy Manifest Sec 20.2 ("Instruction Accuracy": the
  one "instruction-like" event this Release implements, RESET, is
  validated against Motorola's documented behavior and deterministic
  test cases).

## What remains deferred

- Bus cycle counts for the two vector reads.
- Wait states or DMA-stealing interaction during RESET.
- Any interrupt/exception timing.

These are Custom Chipset / Machine Timing milestone concerns, not
fabricated or approximated here.
