# R0308 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2).

- Encoding: derived by direct `+0x40` substitution into R0306's/
  R0307's own already-frozen word-size MATCH values, re-verified
  against Musashi's own compact table for two representative rows
  before trusting the general substitution.
- Register-list decode, the multi-register transfer loop (both
  directions, both bit orderings), and predecrement's own split-word
  write ordering are all fully and correctly implemented, matching
  real MC68000 hardware's own documented behavior exactly.
- **With this Release, MOVEM reaches its own COMPLETE scope**: both
  sizes, both directions, every legal addressing form (twenty-eight
  total table rows across R0306/R0307/R0308) — no remaining
  addressing-mode or size gap of any kind.
- The non-atomic mid-instruction failure policy (R0306's own
  disclosed choice) applies identically at both sizes, including the
  genuinely finer-grained partial-failure state predecrement's own
  split-word write can expose (a failure on the SECOND 16-bit write
  leaves the first already committed, within what appears externally
  as a single register's own transfer).
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware's own MOVEM.L cycle count depends
  on the number of registers actually transferred, and takes longer
  per register than MOVEM.W — this codebase models the register-
  transfer outcome only, not timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release).
