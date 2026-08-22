# R0309 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2).

- Encoding: derived programmatically, bit-by-bit, from Musashi's own
  compact opcode table strings, re-verified by hand before
  implementation.
- The byte-interleaved transfer mechanism, the partial-register-write
  asymmetry between `.W` and `.L`, signed-displacement handling, and
  the disclosed non-atomic failure policy are all fully and correctly
  implemented, matching real MC68000 hardware's own documented
  behavior exactly.
- **MOVEP's own historical purpose** (talking to 8-bit-wide
  peripheral chips over a 16-bit address bus, matching the real
  Amiga's own CIA chip access pattern) is acknowledged explicitly but
  remains entirely UNMODELED — Aminds' own Custom Chips emulation is
  out of scope for the CPU Architecture milestone (Manifest Sec
  20.1/20.3). This Release implements MOVEP's own CPU-side data-
  transfer mechanism only, with no peripheral-side behavior of any
  kind.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release).
