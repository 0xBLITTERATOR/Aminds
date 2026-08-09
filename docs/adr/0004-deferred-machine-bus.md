# ADR-0004: Deferred Machine Bus Abstraction

**Status:** Accepted
**Release:** R0002_Machine_Skeleton
**Date:** 2026-08-09

## Context

The historical Amiga has a real hardware bus, with Agnus arbitrating
access between the CPU, Chip RAM and the custom chipset (Manifest
Sec 18.2, Sec 18.3). It would be possible to introduce a software Machine
Bus abstraction now, in R0002, so every future subsystem communicates
through it from the start.

## Alternatives Considered

- **Introduce a Machine Bus now**, mediating all inter-subsystem
  communication, even though CPU, Memory, Timing and Chipset are all
  still empty placeholders with no real state or behavior to arbitrate
  between. Rejected.
- **Defer the Machine Bus** until a subsystem genuinely needs to
  communicate with another. Chosen.

## Decision

R0002 does not introduce a Machine Bus abstraction. The four subsystems
in the Machine Skeleton have no communication path between them at all
today — there is nothing yet for a bus to mediate.

## Rationale

A bus abstraction's entire purpose is arbitrating contended access to
shared resources. Right now there are no shared resources: each
subsystem is an inert placeholder that only initializes and resets
itself. Building an arbitration mechanism with nothing to arbitrate is
speculative complexity, which the Manifest treats as a risk to be
justified, not a default (Sec 4.6, "Historical Hardware Constraints Over
Modern Patterns"; Roadmap Sec 10, "Incremental Progress" — one new
architectural concept per Release, and the Machine Skeleton's concept is
subsystem boundaries and lifecycle, not bus arbitration as well).

## Consequences

- The first Release that gives the CPU a real reason to read Memory (most
  likely early in the CPU Architecture or Memory System milestone) must
  revisit this decision. At that point, the real question becomes
  concrete and answerable: does the CPU call Memory directly, or through
  a mediating Machine Bus that can later model Agnus's arbitration rules?
  This ADR takes no position on that future answer.
- Until then, `am_machine_t` simply owns four independent subsystems
  side by side, with no coupling between them — satisfying the Manifest's
  No Hidden Coupling principle (Sec 16.3) by construction, since there is
  no coupling of any kind yet, hidden or otherwise.

## Future Implications

Revisit this decision no later than the first Release that requires one
subsystem to read or modify another's state. That Release's own
Architecture Review (Gate 2) should explicitly reference this ADR rather
than silently introducing ad hoc cross-subsystem calls.
