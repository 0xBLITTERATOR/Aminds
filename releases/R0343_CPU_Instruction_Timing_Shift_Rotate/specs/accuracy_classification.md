# R0343 — Accuracy Classification

**Classification: Cycle-Accurate (Manifest Sec 17.6), all 103 rows
`EXACT` — no convention, no maximum, no divergence, no exception-list
entry.**

- The register forms publish the documented **formula**, not a
  transcribed cell. ADR-0014 Decision 1 defines `EXACT` as "the
  documented cell **or formula**", and Decision 4 assigns `n` to "the
  handler, which alone knows it" — so a computed `n` is EXACT by the
  contract's own terms, not a weaker classification.
- The 7 memory cells are compositions of Table 8-7's printed `8(1/1)`
  base with Table 8-1's word EA times, double-entry verified against
  two independent derivations.
- Real bus access was measured for every tested form. Register forms
  perform exactly `(1/0)` — one opcode fetch, no data access — **at
  every count**, including 0, 63, and the ROXL/ROXR zero-net-effect
  periods. Memory forms match their composed cell exactly. There is no
  shortfall or surplus anywhere, so no Class P entry and no addition
  to the exception list.
- **Not Class M.** Table 8-7 carries no `*`; its formulas are exact,
  unlike Table 8-4's starred DIVS/DIVU/MULS/MULU. The next batch
  (Table 8-8) will be the first since R0326 to publish `MAXIMUM`.
- **Not modelled, by scope (unchanged from ADR-0014):** nothing is
  charged; the machine's observable timeline is unaffected.
- No transcription cell used by this batch is flagged or quarantined.
- **Table 8-7 is now closed** — 103 rows here plus R0326's own
  proof-set `LSL.W #n,Dn`.
