# R0295 — Accuracy Classification

**Classification: Cycle-Approximate / Functionally Accurate** (Manifest
Sec 4.2), same tier as every prior CPU Architecture Release.

- Encoding: derived by direct bit-position cross-check against TST's
  own already-frozen constants, not re-verified against a fresh
  primary-source live fetch this Release.
- **Known, explicitly disclosed simplification**: real MC68000
  hardware performs TAS's own read-modify-write as an indivisible
  locked bus cycle. This codebase performs it as two ordinary,
  separately-fallible read/write steps, the same template every other
  memory-form handler in this codebase uses. This is functionally
  identical for single-CPU emulation (Aminds' own actual target); the
  indivisibility guarantee only matters for multiprocessor
  synchronization, entirely outside this milestone's own scope
  (Manifest Sec 20.1/20.3).
- No bus-cycle timing is modeled (unchanged posture, every prior
  Release).
- No odd-address (Address Error) checking is performed on any
  computed effective address (unchanged posture, every prior
  Release).
