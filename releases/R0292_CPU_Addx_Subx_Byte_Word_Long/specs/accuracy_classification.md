# R0292 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: the R/M bit position was derived by direct cross-check
  against ADD's own already-implemented `Dn,-(An)` constant
  (`0xD120`), not re-verified against a fresh primary-source live
  fetch this Release.
- CCR formula: reuses ADD's/SUB's own already-proven carry/borrow/
  overflow formula, extended with the X term the same way R0291's own
  NEGX extended NEG's formula; the sticky-Z rule reuses R0291's own
  `set_negx_nz_flags` verbatim.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
