# R0293 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against AND's/
  OR's own already-frozen constants, not re-verified against a fresh
  primary-source live fetch this Release.
- Decimal-correction algorithm: hand-verified against four known
  decimal examples (see `abcd_sbcd_semantics.md`) rather than merely
  transcribed from a secondary source.
- **N and V are architecturally "Undefined" per the Motorola manual
  itself** — this codebase does NOT claim its own N/V resolution
  matches real, unspecified silicon behavior on any particular chip
  revision. The chosen resolution (N from result sign bit, V
  unconditionally cleared) is an explicit, documented engineering
  decision, not a historical-accuracy claim, made because no primary-
  source-confirmed formula exists for either field. This is flagged
  here explicitly rather than silently presented as authoritative.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
