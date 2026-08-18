# Docs — R0140

## No new ADR

Reasoned fresh — the 17th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives, reused unchanged from R0132's
  own Indexed/R0138's own PC-relative Displacement findings, combined.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's own finding; the brief-extension-
  word index-decode formula and the `pc+2` base are each
  addressing-mode-level facts already proven separately (R0132,
  R0138), reused directly. Combining two already-proven pieces at one
  mechanism is a data-flow detail, not a new architectural boundary.

No genuinely new architectural pattern is introduced.
