# ADR-0005: CPU-to-Memory Interaction — Direct Call, Not a Machine Bus (Yet)

**Status:** Superseded (2026-08-24, Memory System milestone close).
The direct call survives as the SYNTAX of the interaction, but both
halves of this ADR's substance have been replaced by accepted
successors: the "not a Machine Bus (yet)" half by ADR-0015 (the six
accessors ARE the timed bus-cycle path since R0352), and the
interim-store half by ADR-0016 (the historical address map since
R0355). R0003's own frozen specification is deliberately NOT edited
(Manifest Sec 11.2 *[R0455, 2026-09-11: the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze]*); this status line is the retirement record.
**Release:** R0003_CPU_Reset_Sequence
**Date:** 2026-08-09

## Context

ADR-0004 (R0002) deliberately declined to introduce a Machine Bus
abstraction because no subsystem had a real reason to communicate with
another yet. It explicitly named this moment: "The first Release that
gives the CPU a real reason to read Memory ... must revisit this
decision." R0003 is that Release: the MC68000 RESET exception sequence
requires the CPU to read the initial SSP and PC from Memory.

## Alternatives Considered

- **Introduce a Machine Bus now**, mediating CPU-Memory access in
  anticipation of future Chipset/DMA arbitration. Rejected: Chipset and
  DMA remain inert placeholders in R0003; there is nothing yet to
  arbitrate between. Building arbitration logic for one caller and one
  callee is speculative complexity (Manifest Sec 4.6) and would also
  smuggle a second architectural concept into a Release whose one
  concept is CPU RESET (Roadmap Sec 10).
- **CPU calls Memory directly, through Memory's own owned accessor
  function (`am_memory_read32`)**, never touching `memory->data`.
  Chosen. Matches State Ownership (Manifest Sec 15.6): Memory remains
  sole owner and validator of its own array; CPU only calls Memory's
  public interface.

## Decision

R0003 resolves ADR-0004's deferred question: for as long as only the
CPU needs to read Memory, `am_cpu_reset(cpu, memory)` calls
`am_memory_read32` directly. No Machine Bus abstraction is introduced.

## Rationale

The reasoning is unchanged from ADR-0004: a bus abstraction's purpose is
arbitrating contended access to shared resources. Chipset and DMA still
have no real state or behavior, so there is still only one actor
(the CPU) touching Memory. Introducing arbitration logic with a single
caller is speculative complexity, not justified engineering (Manifest
Sec 4.6, "Historical Hardware Constraints Over Modern Patterns").

## Consequences

- `am_cpu_reset`'s signature gains a `const am_memory_t *memory`
  parameter; `am_machine_reset` is the only caller, threading
  `&machine->memory` through. This is a deliberate, planned evolution
  of R0002's placeholder signature (Manifest Sec 24.2), not a
  regression — R0002 defined no real reset behavior to preserve.
- CPU never reaches into `memory->data` directly; it only calls
  `am_memory_read32`.
- This decision is interim and narrowly scoped: it resolves the
  question for exactly one caller (CPU) and one callee (Memory). It
  does not establish a general subsystem-communication pattern.

## Future Implications

Revisit no later than the first Release in the Custom Chipset
milestone that gives Agnus/DMA a genuine reason to also access Memory,
or to contend with the CPU for it (Manifest Sec 18.2, Sec 18.3 - Agnus
Bus Arbitration). At that point a real Machine Bus mediating
arbitration becomes concrete and necessary, exactly as ADR-0004
anticipated. Until then, this direct-call pattern must not be copied
to any other subsystem pair without its own ADR review — this ADR
covers CPU <-> Memory only.
