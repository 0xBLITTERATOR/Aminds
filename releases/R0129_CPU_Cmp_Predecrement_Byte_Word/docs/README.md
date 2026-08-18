# Docs — R0129

## No new ADR

Reasoned fresh — the 6th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`read16` primitives, reused unchanged from SUB's
  own R0097 byte/word Predecrement finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0128's own `.L`-size finding, now
  re-confirmed narrowed to byte/word width, including the A7
  stack-alignment exception already established project-wide.

No genuinely new architectural pattern is introduced. This Release
bundles byte and word into a single Release — for CMP this is a
structural guarantee, not a release-granularity choice.
