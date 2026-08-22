# R0298 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against LEA's
  own already-frozen constants, not re-verified against a fresh
  primary-source live fetch this Release.
- CCR resolution: `N`/`Z`/`V`/`C` are "Undefined" per the Motorola
  manual in the cases this codebase leaves them untouched (the no-trap
  branch for all four; every branch for `Z`/`V`/`C`). This codebase
  does NOT claim its own "leave untouched" choice matches real,
  unspecified silicon behavior on any particular chip revision — it is
  an explicit, documented engineering decision, the same disclosure
  class R0293's own ABCD/SBCD/NBCD resolution already established for
  a different (but related) "Undefined" question.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release).
- Scoped to the register-direct source form only this Release; the
  remaining eleven addressing forms are a genuine, disclosed scope
  gap, not a hidden limitation.
