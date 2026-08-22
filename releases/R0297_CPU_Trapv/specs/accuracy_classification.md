# R0297 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: a fixed single-word opcode, verified against the already-
  documented `0x4E70`-`0x4E77` reserved sub-range.
- Semantics: reuses `am_cpu_raise_exception`'s own already-proven
  frame-push mechanics verbatim, and TRAP's own already-established
  "push the next instruction's address" convention.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
