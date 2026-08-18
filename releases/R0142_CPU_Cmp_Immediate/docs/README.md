# Docs — R0142

## No new ADR

Reasoned fresh — the 19th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from ADD's own R0085/
  SUB's own R0121 Immediate finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's own finding. The single-fallible-
  read shape is a simplification, not a new mechanism — Immediate has
  fewer moving parts than every prior mechanism, not different ones.

No genuinely new architectural pattern is introduced.
