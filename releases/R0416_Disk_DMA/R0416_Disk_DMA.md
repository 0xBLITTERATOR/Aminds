# R0416 — Disk DMA

**Status:** OPEN, at Gate 2 — **Date:** 2026-08-28 — **New ADR:**
ADR-0031 (Proposed) — Gate 2 via `gate-architecture-review`;
Gate 3 escalation per rule 13.

## Scope

The disk controller on the fixed grid's three disk slots (their
first consumer): the double-write arming interlock, the named
drive boundary (this release's test seam; the ADF layer will EXTEND it — M-9), read/write DMA
with WORDSYNC/resync, DSKBYTR/DSKDATR, the two interrupts, the
two documented hardware bugs recorded-not-modeled. NO drive, NO
medium, NO ADF (triggers intact).

## Gate history

- **Gate 0 (2026-08-28):** record under the protocol — 90-node
  union dispositioned, F-DK1…F-DK8.
- **Gate 1 (2026-08-28):** ADR-0031 + design. Gate-1 verification
  shown: NO existing test writes DSKLEN (sweep: zero hits), so
  the interlock keeps every existing DMACON.DSKEN write inert by
  construction. *(Corrected at Gate 2: this sweep missed READ
  selects — see the attempt-1 entry; one witness casualty exists.)*
- **Gate 2, attempt 1 (2026-08-28): FAIL** — five blockers; the
  decisive B-1 is structural: the chipset's storage view is CONST
  (ADR-0026 D4's explicit decision) and this is the model's first
  memory-WRITING channel — **the write-path choice (fold into
  R0416 amending ADR-0026 D4, vs a preceding corrective) is
  FRANCESCO'S, pending**. B-2 DSKBYTR's read-effect route
  (strobe-shaped, applied); B-3 the DMACON run condition
  (applied); B-4 the binding spec (written at B-1's resolution —
  it must state the write path); B-5 the $DFF008 witness casualty
  (silent rot; claims restated everywhere, the test edit at
  Gate 3). M-1…M-8 (SRC-7, the per-bug reasons, the contract
  claim deleted, the M-4 merge, CC-26, the ungated input path,
  CC-27, M-8's disclosure) and m-1…m-8 applied. Report archived.
- **Gate 1 line, corrected per B-5:** the "no casualty" claim was
  too narrow — reads of the seven new selects were unswept; one
  silent-rot witness exists ($DFF008), repaired at Gate 3.
- **Gate 2, re-attempt:** after Francesco's B-1 decision + the
  spec.
