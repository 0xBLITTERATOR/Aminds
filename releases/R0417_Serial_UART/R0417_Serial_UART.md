# R0417 — Serial UART

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0032 (Proposed) — Gate 2 via `gate-architecture-review`;
Gate 3 escalation per rule 13 (bit-serial timing, a new engine
class).

## Scope

Paula's UART: SERDAT/SERDATR/SERPER, bit-level TX/RX at N+1-CCK
timing, TBE/RBF/OVRUN via the backbone, UARTBRK's owner, the
RXD/TXD seam (test-injection now, host bridge later — a seam, not
a contract), and the DiagROM instrument (R0415's adoption: the
chipset's first external oracle, tools-side, never in verify). NO
DMA, no slots, no arbiter surface.

## Gate history

- **Gate 0 (2026-08-28):** record under the protocol with the
  corrected tools — 65-node union, F-SR1…F-SR6, SRC-8.
- **Gate 1 (2026-08-28):** ADR-0032 + design.
- **Gate 2:** in progress.
