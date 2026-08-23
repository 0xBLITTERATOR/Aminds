# R0337 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 52 forms
`EXACT` — no convention, no maximum, no divergence.**

- The 6 `op #,Dn` cells (ADDQ/SUBQ at B/W/L) and 4 `op #,An` cells
  (ADDQ/SUBQ at W/L) are complete, standalone transcriptions of Table
  8-5's own printed values — not compositions, confirmed against
  `handle_addq_b_dn`'s and `handle_addq_w_an`'s own zero-memory-access
  bodies. The ADDQ-vs-SUBQ Word `op #,An` asymmetry (`4(1/0)` vs
  `8(1/0)`) is a genuine, printed fact confirmed against both
  mnemonics' own real handler code (structurally identical, differing
  only in the documented `n`).
- The 42 remaining forms are `Table 8-5 op #,M base + Table 8-1 EA`
  compositions, the same mechanism every prior Table 8-5 batch used.
- Every addressing mode was measured directly against real bus
  behaviour at least once for both mnemonics (24 of the 52 forms) — no
  divergence found for any form measured. All four `op #,An` forms
  were measured exhaustively, confirming the ADDQ-vs-SUBQ asymmetry
  against real bus behaviour directly.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Table 8-5 is now closed entirely** by this Release, except the six
  ANDI/EORI/ORI-to-CCR/SR forms explicitly deferred to a future Table
  8-12 batch (disclosed at R0334, unaffected by this Release).
