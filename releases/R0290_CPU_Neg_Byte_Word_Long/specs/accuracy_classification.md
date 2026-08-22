# R0290 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against CLR's/
  NOT's own already-frozen constants, not re-verified against a fresh
  primary-source live fetch this Release (same disclosure norm CLR/
  NOT's own R0104 doc comment already established).
- CCR formula: reuses SUB's own already-proven borrow/overflow/X
  formula verbatim with the minuend fixed at 0 — not independently
  re-derived from the Motorola manual's own NEG-specific flag table,
  though the resulting values match it (cross-checked by hand for the
  boundary cases enumerated in `neg_semantics.md`).
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
