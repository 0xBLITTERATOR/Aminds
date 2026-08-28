# R0418 — Ports/Potentiometers

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0033 (Proposed) — the Paula phase's LAST release. Gate 2 via
`gate-architecture-review`; Gate 3 per rule 13.

## Scope

The seven port selects; the pot per-line counter machine with the
target seam; the JOY quadrature counters (Denise-housed, modelled
here per F-PT2's argued exception); the 4-bit I/O port with
Figure 8-6's exact read picture; the Paula-ID zero row. No
interrupts, no DMA, no arbiter surface.

## Gate history

- **Gate 0 (2026-08-28):** record — 48-node union + the two
  decoded figures; F-PT1…F-PT6.
- **Gate 1 (2026-08-28):** ADR-0033 + design.
- **Gate 2:** in progress.
