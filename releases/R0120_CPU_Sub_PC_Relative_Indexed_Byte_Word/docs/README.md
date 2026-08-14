# Docs — R0120

## No new ADR

Reasoned fresh — the 119th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read8` primitives.
- The address-computation formula (base + index + displacement) is
  unchanged from R0119's own already-established finding — narrowing
  the final read's own width is a data-flow detail, not a new
  CPU-Memory interaction shape.

No genuinely new architectural pattern is introduced. This Release
bundles byte and word into a single Release, mirroring ADD's own
R0084 precedent at the identical mechanism — a release-granularity
choice, not an architectural one.
