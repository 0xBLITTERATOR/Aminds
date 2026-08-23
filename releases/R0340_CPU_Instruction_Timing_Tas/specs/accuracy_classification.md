# R0340 — Accuracy Classification

**Classification: Cycle-Accurate for the Register form (Manifest Sec
17.6); Event-Accurate for the 7 memory forms (disclosed simplification
S-2) — all 8 forms `EXACT` in `kind`, no MAXIMUM or CONVENTION cells.**

- The `Register` cell is a complete, standalone transcription of Table
  8-6's own printed value — not a composition, confirmed against
  `handle_tas`'s own zero-memory-access body. No divergence: real
  access matches the published cell exactly.
- The 7 `Memory` forms are `Table 8-6 base + Table 8-1 EA`
  compositions, published exactly as documented. **Disclosed
  divergence, not a defect:** this model's own real bus access is
  uniformly one read short of the published value at every form,
  because this model does not implement the MC68000's own indivisible
  (locked) read-modify-write bus cycle for TAS — a real hardware
  feature independently corroborated by the Amiga Hardware Reference
  Manual (R0325's own Research record, finding F-6: *"the indivisible
  read-modify-write cycle... will not fit into a DMA memory access
  slot"*). Registered as disclosed simplification **S-2** and
  exception-list entry **X-P7**, extending R0326's own Class P
  framework (`specs/instruction_timing_semantics.md` Section 8.4),
  which explicitly anticipated single-operand mnemonics needing this
  treatment.
- Every addressing mode's own real shortfall was measured directly and
  exhaustively (all 7 memory forms, not sampled) — the shortfall is
  exactly one read at every mode, writes identical, confirming the
  hypothesis with no exceptions or partial matches.
- **Not modelled, by scope (unchanged from ADR-0014, extended by S-2):**
  nothing is charged; the machine's observable timeline is unaffected.
  TAS's own real locked-cycle atomicity is a named obligation of the
  future bus-wiring Release (ADR-0015), not this batch's own.
- **Explicitly out of scope, not a gap in this batch's own claimed
  surface:** Scc, TST — the remaining Table 8-6 mnemonics, later
  B8-family slices.
