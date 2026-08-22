# R0296 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: a fixed single-word opcode, verified against the already-
  documented `0x4E70`-`0x4E77` reserved sub-range rather than derived
  from scratch.
- Register-access pattern: verified independently (not assumed
  identical to RTE's own) via a dedicated test that deliberately
  poisons `ssp` and confirms RTR succeeds using only `usp`.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
