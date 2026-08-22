# R0294 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against SWAP's/
  EXT's own already-frozen constants, not re-verified against a fresh
  primary-source live fetch this Release.
- Decimal-correction algorithm: reuses R0293's own hand-verified SBCD
  algorithm with the minuend fixed at 0; independently re-verified
  against five worked examples (see `nbcd_semantics.md`).
- **N and V remain architecturally "Undefined"** per the Motorola
  manual, exactly as R0293's own ABCD/SBCD already established. This
  Release's own resolution (N from result sign, V unconditionally
  cleared) is inherited verbatim, not re-derived, and carries the same
  caveat: it is an explicit engineering choice, not a claim about real
  silicon behavior on any specific chip revision.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
