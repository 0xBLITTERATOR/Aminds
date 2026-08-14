# Docs — R0118

## No new ADR

Reasoned fresh — the 117th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read8` primitives.
- The address-computation formula (`cpu->pc + 2` as base) is
  unchanged from R0117's own already-established finding — narrowing
  the final read's own width is a data-flow detail, not a new
  CPU-Memory interaction shape.

No genuinely new architectural pattern is introduced. This Release
bundles byte and word into a single Release, mirroring ADD's own
R0082 precedent at the identical mechanism — a release-granularity
choice, not an architectural one.
