# R0291 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against CLR's/
  NEG's/NOT's own already-frozen constants, not re-verified against a
  fresh primary-source live fetch this Release.
- CCR formula: the borrow/overflow shape reuses NEG's/SUB's own
  already-proven formula, extended with the X term; the sticky-Z rule
  is transcribed verbatim from the Motorola manual's own CCR effect
  table for NEGX, and the "never overflows at X=1" property was
  independently proven algebraically (see `negx_semantics.md`) before
  being encoded into a test, not merely assumed from the formula
  alone.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
