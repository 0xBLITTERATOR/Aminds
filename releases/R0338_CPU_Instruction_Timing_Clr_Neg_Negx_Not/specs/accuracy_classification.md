# R0338 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 96 forms
`EXACT` — no convention, no maximum, no divergence.**

- The 12 `Register` cells (CLR/NEG/NEGX/NOT at B/W/L) are complete,
  standalone transcriptions of Table 8-6's own printed values — not
  compositions, confirmed against `handle_clr_b`'s own zero-memory-
  access body.
- The 84 remaining forms are `Table 8-6 Memory base + Table 8-1 EA`
  compositions, confirmed against `handle_clr_b_ai`'s own body: a real
  destination read (even though CLR's own read result is discarded)
  followed by a real write — the same read-modify-write bus shape
  ADD/SUB/AND/OR's own memory forms had at Table 8-4.
- Every addressing mode was measured directly against real bus
  behaviour at least once for all four mnemonics (32 of the 96 forms)
  — no divergence found for any form measured.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Disclosed, not a defect:** three pre-existing tests
  (`test_cpu_timing_exposure.c` ×2,
  `test_cpu_timing_access_count.c` ×1) used `CLR.W` as their own
  worked "still un-attached form" example; all three were corrected to
  `TST.W` by this Release, following the exact precedent R0327 already
  established for the same situation.
- **Explicitly out of scope, not a gap in this batch's own claimed
  surface:** NBCD, Scc, TAS, TST — the remaining Table 8-6 mnemonics,
  later B8-family slices.
