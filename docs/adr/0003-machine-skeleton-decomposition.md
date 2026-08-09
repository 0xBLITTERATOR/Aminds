# ADR-0003: Machine Skeleton — Subsystem Decomposition, Ownership and Lifecycle

**Status:** Accepted
**Release:** R0002_Machine_Skeleton
**Date:** 2026-08-09

## Context

R0001 established engineering infrastructure only; no machine-modeling
code exists yet. R0002 must advance the project into the Roadmap's
"Machine Skeleton" milestone: structural boundaries for the future
virtual Amiga machine, without implementing any historical behavior
(Manifest Sec 15, Sec 25.2).

Two decisions needed to be made together, because they constrain each
other: how the machine is decomposed into subsystems, and what its
minimal execution lifecycle looks like before real CPU timing exists.

## Alternatives Considered

**Decomposition:**
- **A single, undivided `am_machine_t` with no internal subsystem
  structure.** Rejected: it would not establish the ownership
  boundaries the Manifest already requires (State Ownership Principle,
  Sec 15.6 — CPU, Memory, Chipset each own distinct state), and would
  force a disruptive refactor once real CPU/Memory/Chipset behavior
  arrives.
- **Four subsystems (CPU, Memory, Timing, Chipset) coordinated by a
  top-level `am_machine_t`, each owning only its own state.** Chosen.
  Matches both the Manifest's own architecture chapters (Part IV has a
  dedicated chapter per subsystem) and the Roadmap's own milestone
  sequence (CPU Architecture, Machine Timing, Memory System, Custom
  Chipset are each a separate future milestone).

**Lifecycle / execution model:**
- **Define `am_machine_step()` as one CPU instruction now.** Rejected:
  no MC68000 model exists yet (CPU Architecture is a later milestone);
  this would fabricate historical behavior prematurely, which the
  Manifest explicitly prohibits (Sec 4.2, Sec 6.4).
- **Omit a step function entirely until real timing exists.** Rejected:
  it would leave the lifecycle shape (init → reset → step → shutdown)
  unproven and untested until a much larger, riskier future Release.
- **Define `am_machine_step()` now as a deliberately abstract
  placeholder advance, with its real meaning explicitly deferred.**
  Chosen. It proves the lifecycle shape is coherent and testable today,
  without pretending to model anything historical.

**Allocation strategy:**
- Dynamic allocation (`malloc`) for `am_machine_t`. Rejected: contradicts
  the no-dynamic-allocation rule already fixed for machine-modeling code
  in `releases/R0001_Project_Foundation/specs/coding_standard.md`.
- **Caller-owned, statically or stack-allocated storage**, passed by
  pointer to every function. Chosen, as a direct, unmodified continuation
  of R0001's decision — no new ADR was needed for the allocation strategy
  itself, only for how it is enforced (see Consequences).

## Decision

The Machine Skeleton is `am_machine_t`, coordinating four subsystems —
`am_cpu_t`, `am_memory_t`, `am_timing_t`, `am_chipset_t` — each an
architectural placeholder with no historical behavior. The machine
exposes exactly four lifecycle functions: `am_machine_init`,
`am_machine_reset`, `am_machine_step`, `am_machine_shutdown`. All
storage is caller-owned; no subsystem is directly accessible from
outside the machine except through the machine's own struct fields.

## Consequences

- `am_machine_init` can only reliably detect a genuine double-init if
  the caller zero-initializes memory first (static/global storage does
  this automatically in C; stack storage does not). This precondition is
  now documented explicitly in `am_machine.h`, after being found by
  R0002's own test suite during implementation — the tests themselves
  did not follow it at first, which is exactly the kind of memory-safety
  subtlety ADR-0001 anticipated the human reviewer could not be expected
  to catch unaided.
- `am_machine_step`'s real meaning (instruction? bus cycle? something
  else?) is an open question this ADR deliberately does not answer. It
  will be resolved by a future ADR when the Machine Timing milestone
  begins.
- Every future subsystem-specific Release (CPU Architecture, Machine
  Timing, Memory System, Custom Chipset) fills in one placeholder
  subsystem's real state and behavior, without changing `am_machine_t`'s
  external shape.

## Future Implications

The Machine Timing milestone must produce a new ADR redefining what
`am_machine_step` means once the CCK-based clock (Manifest Sec 17.2)
exists — this ADR's placeholder definition is explicitly provisional.
