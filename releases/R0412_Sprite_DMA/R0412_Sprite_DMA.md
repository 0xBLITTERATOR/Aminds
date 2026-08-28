# R0412 — Sprite DMA

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0028 (Proposed) — **Model:** session default (no pin); Gate 2
via `gate-architecture-review`; Gate 3 escalation per rule 13.

## Scope

The eight sprite DMA channels on the fixed grid's odd $18-$37 slots:
state machine (node00C8), 48 registers into R0411's one decode
table, arm/disarm write semantics, bitplane precedence (F-BP12),
SRC-1 discharged by derivation. Agnus side only — Denise semantics
deferred, named (F-SP11).

## Gate history

- **Gate 0 (2026-08-28):** research record — the first under
  `GATE0_RESEARCH_PROTOCOL.md`: sweep shown (110 nodes), full
  disposition table, F-SP1…F-SP13, SRC-1 dissolved by
  BPU-parameterized derivation, I-9 numbered.
- **Gate 1 (2026-08-28):** ADR-0028 + design (state table, slot
  map, engine, eight suite groups).
- **Gate 2:** in progress.
