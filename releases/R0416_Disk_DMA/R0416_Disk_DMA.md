# R0416 — Disk DMA

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0031 (Proposed) — Gate 2 via `gate-architecture-review`;
Gate 3 escalation per rule 13.

## Scope

The disk controller on the fixed grid's three disk slots (their
first consumer): the double-write arming interlock, the named
drive boundary (the ADF layer's future contract), read/write DMA
with WORDSYNC/resync, DSKBYTR/DSKDATR, the two interrupts, the
two documented hardware bugs recorded-not-modeled. NO drive, NO
medium, NO ADF (triggers intact).

## Gate history

- **Gate 0 (2026-08-28):** record under the protocol — 90-node
  union dispositioned, F-DK1…F-DK8.
- **Gate 1 (2026-08-28):** ADR-0031 + design. Gate-1 verification
  shown: NO existing test writes DSKLEN (sweep: zero hits), so
  the interlock keeps every existing DMACON.DSKEN write inert by
  construction — no casualty class exists for this release.
- **Gate 2:** in progress.
