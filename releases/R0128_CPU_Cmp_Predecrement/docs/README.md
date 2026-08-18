# Docs — R0128

## No new ADR

Reasoned fresh — the 5th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from SUB's own R0095
  Predecrement finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's own finding; the Predecrement side
  effect itself (including its own decrement-then-read, commit-only-
  on-success ordering) is an addressing-mode-level fact already proven
  by MOVE/ADD/SUB, reused directly.

No genuinely new architectural pattern is introduced.
