# R0300 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against ABCD's
  own already-frozen constants and AND's own opmode/mode-field
  structure, not re-verified against a fresh primary-source live
  fetch this Release.
- Semantics: EXG's own "no flags affected at all" claim is a
  well-defined, unambiguous rule per the Motorola manual (unlike
  ABCD/SBCD/NBCD's or CHK's own "Undefined" fields) — no resolution
  judgment call was needed here.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking applies — EXG performs no
  Memory access at all, so this concern is structurally absent for
  this instruction specifically.
