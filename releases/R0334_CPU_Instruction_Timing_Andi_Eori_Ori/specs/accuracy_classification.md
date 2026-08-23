# R0334 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 72 forms
`EXACT` — no convention, no maximum, no divergence.**

- The 9 `ANDI/EORI/ORI #,Dn` cells (B/W/L for each mnemonic) are
  complete, standalone transcriptions of Table 8-5's own un-marked
  `op #,Dn` cells — not a composition, confirmed against
  `handle_andi_b_dn`/`handle_eori_b_dn`/`handle_ori_b_dn`'s own
  single-bus-access bodies. ANDI's own Long value (`14(3/0)`) is
  transcribed distinctly from EORI/ORI's shared `16(3/0)`, confirmed
  against the primary source text directly and against
  `handle_andi_l_dn`'s own real bus-access count (identical to its
  siblings' — the difference lives in `n` only, not `r`/`w`).
- The 63 remaining forms are `Table 8-5 op #,M base + Table 8-1 EA`
  compositions, the same mechanism R0333's own ADDI/SUBI batch used.
- Every addressing mode was measured directly against real bus
  behaviour at least once for all three mnemonics (23 of the 72 forms)
  — no divergence found for any form measured, including `ANDI.L #,Dn`
  explicitly.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Explicitly out of scope, disclosed:** `handle_andi_b_ccr`,
  `handle_andi_w_sr`, `handle_eori_b_ccr`, `handle_eori_w_sr`,
  `handle_ori_b_ccr`, `handle_ori_w_sr` — confirmed to belong to Table
  8-12 (Miscellaneous), a different table entirely, deliberately left
  `UNAVAILABLE` and owned by a future batch. CMPI, MOVEQ, ADDQ, SUBQ —
  the remaining Table 8-5 mnemonics, later B7-family slices.
