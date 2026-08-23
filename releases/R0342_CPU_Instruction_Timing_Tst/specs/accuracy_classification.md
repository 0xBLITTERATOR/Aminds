# R0342 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 24 rows
`EXACT` — no convention, no maximum, no divergence, no exception-list
entry.**

- The register-form constants (`k_timing_tst_{b,w,l}_reg`, all
  `(4,1,0)`) are complete, standalone transcriptions of Table 8-6's
  own printed Register cell — not compositions, confirmed against
  `handle_tst_b`/`handle_tst_l`'s own zero-explicit-memory-access
  bodies.
- The 21 memory-form constants are compositions of Table 8-6's own
  printed Memory base (`4,1,0`, identical to Register) with Table
  8-1's own EA-calculation time, double-entry verified (Section 2.4 of
  `instruction_timing_tst_semantics.md`) against two independent
  computation paths before any implementation code was written.
- Every one of the 24 forms was measured directly against real bus
  behaviour, exhaustively — real access matches the documented,
  published cell exactly at every form. Unlike R0340's own TAS
  finding, there is no shortfall to disclose here: TST's own handlers
  perform exactly the documented access count, with no locked or
  indivisible bus cycle involved.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Table 8-6 is now closed.** Its own one standing exception — Scc's
  own missing memory-form addressing modes — was disclosed in full at
  R0341 as a pre-existing CPU-implementation gap, out of this
  milestone's own scope, not a timing question this batch could
  resolve.
