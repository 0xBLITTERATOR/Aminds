# Docs — R0130

## No new ADR

Reasoned fresh — the 7th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives, reused unchanged from MOVE's
  own R0037/SUB's own R0099 Displacement finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's own finding; the two-fallible-
  operation Displacement address-computation shape is an addressing-
  mode-level fact already proven by MOVE/ADD/SUB, reused directly.

No genuinely new architectural pattern is introduced.
