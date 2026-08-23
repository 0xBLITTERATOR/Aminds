# R0346 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 28 rows
`EXACT`. Four forms carry one new Class P exception-list entry.**

- All 28 constants are complete, standalone transcriptions of Table
  8-10's printed cells. **Nothing is composed with Table 8-1** — this
  table folds the effective-address time into each cell — so this is
  the first batch since R0327 with no EA composition step at all.
- **X-P11** (new): JMP `(An)`, JMP `(d8,An,Xn)`, JMP `(d8,PC,Xn)` and
  JSR `(An)` each perform one read fewer than documented. Uniform
  deficit, writes identical, cause S-1's fetch-ahead. Published values
  remain the documented ones per ADR-0014's contract.
- The other 24 forms match their documented `r`/`w` exactly against the
  real bus. LEA and PEA match at every mode.
- **Noted, not flagged:** JMP documents more reads than JSR at the two
  indexed modes despite doing less work. Assessed against R0326 Sec
  8.3's quarantine criteria and deliberately left unflagged — the cell
  is possible, and F-10 flagged two other cells in this same table
  while leaving this one alone. Rolled out as printed.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- **Table 8-10 is NOT closed** by this Release: MOVEM's 28 rows remain,
  and carry two quarantined cells that their own Release must settle.
