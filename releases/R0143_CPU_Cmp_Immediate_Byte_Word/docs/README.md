# Docs — R0143

## No new ADR

Reasoned fresh — the 20th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16` primitive, reused unchanged from R0142's own
  Immediate finding, narrowed exactly as every prior byte/word wave.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's/R0125's own finding.

No genuinely new architectural pattern is introduced. This Release
closes CMP's own Immediate mechanism — the TENTH and FINAL of CMP's
own ten mechanisms — and with it, **CMP's own entire addressing-mode
surface reaches 100% completion**.
