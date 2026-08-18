# Docs — R0136

## No new ADR

Reasoned fresh — the 13th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from ADD's own R0078/
  SUB's own R0113 Absolute Long finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's own finding; the full-32-bit
  address computation (no sign-extension) is an addressing-mode-level
  fact already proven by ADD/SUB, reused directly.

No genuinely new architectural pattern is introduced.
