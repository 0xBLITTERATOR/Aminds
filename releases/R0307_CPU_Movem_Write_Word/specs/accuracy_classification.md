# R0307 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- Encoding: cross-checked directly against Musashi's own opcode table
  and handler source before implementation, with the predecrement
  form verified byte-for-byte against an explicit fixed-pattern row.
- Register-list decode, low-word truncation on write, the multi-
  register transfer loop, predecrement's own reversed bit order and
  decrement-before-write ordering, and address computation for all
  six in-scope forms are all fully and correctly implemented.
- **With this Release, MOVEM.W reaches its own COMPLETE addressing
  surface** (both directions, all fourteen legal forms combined across
  R0306 and R0307) — only `.L` size remains before MOVEM's own entire
  scope closes.
- **The non-atomic mid-instruction failure policy is a deliberate,
  disclosed choice, re-applied identically to the write direction**:
  writes already committed before a failure remain committed, matching
  real MC68000 hardware's own non-atomic behavior.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware's own MOVEM cycle count depends on
  the number of registers actually transferred — this codebase models
  the register-transfer outcome only, not timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release) — the six in-scope forms compute
  addresses without alignment verification, matching every prior
  Memory-accessing handler's own current posture.
