# R0409 — Agnus Skeleton: Beam, DMACON, VERTB

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0025 (the Agnus skeleton).

First release of the Agnus component (milestone order: after the CIA
phase closed at R0408). Single release; Gate 3 on Opus per rule 13
(new chipset state, a new memory attach).

## 1. Why it exists

The milestone reaches Agnus with none of Agnus's DMA clients in
existence. The honest first claim is the skeleton: the beam made
readable (VPOSR/VHPOSR from the master clock's own counters), the
DMA control register with its documented SET/CLR protocol (gating
nothing yet, and saying so), and VERTB — the first custom-chip
hardware interrupt source — wired into the R0407 backbone at the
frame wrap. The arbiter is confirmed rather than modified: the fixed
channels' slots are the odd slots the R0356 parity rule already
withholds from the CPU (research record F-AG3), and R0395's class
grid stays checked data until its requesters arrive.

## 2. Gate history

- **Gate 0 (2026-08-28):** research record F-AG1…F-AG9 from the
  complete AHRM cache (745 nodes, closure verified — the three
  completeness correctives structurally satisfied).
- **Gate 1 (2026-08-28):** ADR-0025 + design; the record's five
  scope questions decided (D1-D6; two interpretations I-6/I-7, one
  named deferral).
- **Gate 2:** in progress.

## 3. Deliverables

ADR-0025; `docs/agnus_skeleton_design.md`;
`docs/research_agnus_ground_truth.md`; spec at Gate 2 verdict;
`specs/`, `tests/`, `host/`, `target/` per the standard structure.
