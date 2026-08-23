# R0347 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6). 26 of 28 rows
`EXACT`; 2 rows `CONVENTION` (Class C); 16 rows additionally carry a
Class P exception-list entry.**

- **26 `EXACT` rows** publish Table 8-10's printed formulas evaluated
  at the real register count. ADR-0014 Decision 1 covers a formula as
  readily as a cell.
- **2 `CONVENTION` rows** — X-C3 (MOVEM.L M→R `(An)+`) and X-C4
  (MOVEM.W M→R `(d16,PC)`) — publish values fixed by numbered,
  disclosed conventions rather than transcriptions, discharging R0326
  Sec 8.3's quarantine by the route that section permits. The
  page-image confirmation was **not** performed: the orchestrating
  session cannot obtain the image, and this is recorded rather than
  glossed. Both values are corroborated by measurement (semantics
  Sec 4.1), not adopted on trust.
- **X-P12** (new Class P entry): all 16 memory-to-register forms
  perform one read fewer than documented. Cause is **S-3**, a newly
  registered disclosed simplification — the MC68000's MOVEM M→R reads
  one word beyond the last register transferred and this model does
  not. Deliberately **not** attributed to S-1: instruction prefetch is
  a different mechanism, and conflating them would have put a false
  cause into the permanent record.
- **All 12 register-to-memory forms match** their documented `r`/`w`
  exactly, at every mode, size and register count.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- **Table 8-10 is now closed** — 28 rows here plus R0346's 28.
- One quarantined cell remains open campaign-wide: Table 8-12's RTR,
  which R0326 Sec 8.3 judges semantically impossible (printed 20(2/0),
  proposed 20(5/0)). It belongs to Table 8-12's batch and will be X-C5.
