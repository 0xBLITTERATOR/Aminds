# R0332 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 57 forms
`EXACT` — no convention, no maximum, no divergence.**

- All 57 forms are `Table 8-4 op<ea>,Dn|An base + Table 8-1 EA`
  compositions, the same mechanism every prior batch used — with the
  base held uniform across every addressing mode at each size,
  confirmed to need no conditional bump (unlike ADD/SUB/AND/OR) by
  direct inspection of `handle_cmp_l_dn_dn`, `handle_cmpa_l_an`, and
  `handle_cmpa_l_dn`'s own bodies, none of which contains any
  addressing-mode-dependent cost logic.
- Every addressing mode was measured directly against real bus
  behaviour at least once for both CMP and CMPA (28 of the 57 forms) —
  no divergence found for any form measured. The seven register-direct
  self cases (`CMP Dn,Dn` at B/W/L; `CMPA Dn,An` and `CMPA An,An` at
  W/L) — the batch's own crux claim — were measured exhaustively at
  every applicable size, not merely sampled once, since those are the
  forms where the "no bump" reading is actually at stake.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Pre-existing, out-of-scope gap:** CMP has no `An`-source dispatch
  row at any size (confirmed by exhaustive handler enumeration against
  the expected 11-mode grid). This is a dispatch-table addressing-mode
  gap, not a timing-data gap — no cell is missing from this batch's own
  scope because of it, and filling the gap is not this Release's job
  (Smallest Correct Change, Manifest Sec 6.5).
