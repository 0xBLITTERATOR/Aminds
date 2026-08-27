# R0410 — Bitplane DMA

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0026 (bitplane DMA: the fetch engine and the threaded storage
path).

Agnus's first real piece of work (Roadmap): the fetch engine,
pointers/modulos/DDF/DIW-vertical, and the slot theft — the first
real perturbation of the arbiter (H-2/H-3's first stress), with no
Denise: the observables are the arbiter, the registers and the
latches, not pixels. Single release; Gate 3 on Opus per rule 13.

## Gate history

- **Gate 0 (2026-08-28):** research record F-BP1…F-BP7, sweep
  executed and shown first (the meta-corrective's first governed
  release).
- **Gate 1 (2026-08-28):** ADR-0026 + design. The architectural
  centre: the **threaded storage path** — the per-CCK fetch reads
  chip storage through a call-argument view (no stored pointers, no
  cycles; ADR-0015 D13's DMA sextet finally consumed by a real DMA
  participant), and the bus API grows the argument in one pass.
- **Gate 2:** in progress.
