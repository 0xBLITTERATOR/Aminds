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
- **Gate 2, attempt 2 (2026-08-28, scoped): FAIL** — the fold's
  accounting: B-6 the cascade deeper than declared; B-7 the
  amendment surface wider (ADR-0015 D2(b), ADR-0022, the header
  contract block — all amended in place at rev 3); B-8 CC-27's
  "unsourced" premise FALSE (node0060 defines ER; the silent-grep
  cause became the guide's A-iv-bis); B-9 the witness pinned
  ($DFF1F6); B-10 the re-arming assertions. Francesco's option (A)
  confirmed viable: the de-consted tree built and ran 133/133.
  Applied as rev 3. Report archived.
- **Gate 2, attempt 3 (2026-08-28, scoped): FAIL** — B-11 the
  cascade is FOURTEEN signatures (minimal closure; attempt 2's
  seven was its own miscount — 26,908/0 re-confirmed on the
  minimal fold); B-12 B-8's repair had missed the design's two
  copies; B-13 the Consequences bullet and the ADR-0026 note
  carried retracted claims. M-18…M-22 (check-4 scope pinned to all
  of src/machine/; the witness ground corrected to the manual's
  own RESERVED rows — exactly twelve never-listed offsets),
  m-17…m-20 (including the SECOND rot-prone witness at $DFF180,
  named for the Denise release). Applied as rev 4. Report
  archived.
- **Gate 2, attempt 4 (2026-08-28, scoped): PASS WITH
  CONDITIONS** — the fourteen-signature enumeration verified exact
  in both authority documents (the reviewer re-derived both
  inherited numbers rather than trusting them: the fourteen
  against the four public headers, the twelve never-listed offsets
  against node0060 — third derivation); B-12/B-13 verified
  repaired. Four one-line conditions (the last "SEVEN" surviving
  ACROSS A LINE BREAK in S-6 — invisible to line-based grep, the
  guide gains A-iv-ter; the revision labels; the attempt-3 status
  entry; check (4) excluding am_memory.c and matching call sites)
  + m-21/m-22, all applied. ADR-0031: **Accepted subject to
  ratification**.
- **Gate 3 (Opus, rule 13):** next.
