# R0310 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- The Group-0 exception frame (all five fields, correct offsets,
  correct push order) is derived directly from Musashi's own
  authoritative implementation and matches real MC68000 hardware's
  own documented behavior for every field EXCEPT one.
- **The IR field is a disclosed placeholder (`0x0000`)**, not a
  faithfully-modeled value — for an instruction-fetch address error,
  no opcode is ever successfully fetched, and this codebase's own
  execution model tracks no persistent instruction-register state
  between calls. This is stated explicitly as a genuine limitation of
  the in-scope portion, not silently approximated; the FULL correct
  behavior is implemented for every other field.
- **Scoped to instruction-fetch alignment only**: word/long DATA-
  access alignment (inside individual instruction handlers) is NOT
  checked by this Release — a disclosed scope gap, not a silent one,
  matching this project's own established "prove the mechanism on the
  simplest trigger first" discipline.
- No bus-cycle timing is modeled for the trap itself (unchanged
  posture, every prior Release).
- Byte-sized accesses correctly have no alignment constraint,
  matching real hardware — this Release does not (and should not)
  introduce any check for them.
