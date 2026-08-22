# R0306 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate, with an
explicitly disclosed scope boundary** (Manifest Sec 4.2).

- Encoding: cross-checked directly against Musashi's own opcode table
  and handler source before implementation, with two entries verified
  byte-for-byte against explicit fixed-pattern rows.
- Register-list decode, sign-extension on load, the multi-register
  transfer loop, and address computation for all eight in-scope forms
  are all fully and correctly implemented.
- **Scoped to word size, read direction only**: `MOVEM.L` and the
  write direction (with its own predecrement bit-order quirk) are not
  yet implemented — a disclosed scope gap, matching this codebase's
  own established "prove the mechanism on its simplest slice first"
  discipline.
- **The non-atomic mid-instruction failure policy is a deliberate,
  disclosed choice, not an oversight**: registers already transferred
  before a failure remain transferred, matching real MC68000
  hardware's own non-atomic behavior — the FIRST instruction in this
  codebase's own history to deviate from the "cpu completely
  unchanged on any failure" idiom every simpler instruction follows.
  This deviation is itself historically accurate, not a shortcut.
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release). Real MC68000 hardware's own MOVEM cycle count depends on
  the number of registers actually transferred — this codebase models
  the register-transfer outcome only, not timing.
- No odd-address (Address Error) checking is performed (unchanged
  posture, every prior Release) — the eight in-scope forms compute
  addresses without alignment verification, matching every prior
  Memory-accessing handler's own current posture.
