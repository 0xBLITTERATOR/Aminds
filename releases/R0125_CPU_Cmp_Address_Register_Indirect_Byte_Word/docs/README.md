# Docs — R0125

## No new ADR

Reasoned fresh — the 2nd consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`read16` primitives, reused unchanged from SUB's
  own R0089 byte/word Address Register Indirect finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's own `.L`-size finding, now
  re-confirmed narrowed to byte/word width.

No genuinely new architectural pattern is introduced. This Release
bundles byte and word into a single Release — for CMP this is a
structural guarantee (no write direction exists at any mechanism,
confirmed at R0124's own Gate 0), not a release-granularity choice the
way it was for ADD/SUB at their own analogous byte/word waves.
