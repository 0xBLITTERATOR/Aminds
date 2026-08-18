# Docs — R0122

## No new ADR

Reasoned fresh — the 121st consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16` primitive, reused unchanged from R0121's own
  `.L`-size finding, just narrowed to one extension word instead of
  two.
- The immediate-is-the-value-not-an-address finding is unchanged from
  R0121's own already-established finding — narrowing the read's own
  width is a data-flow detail, not a new CPU-Memory interaction shape.

No genuinely new architectural pattern is introduced. This Release
bundles byte and word into a single Release, mirroring ADD's own
R0086 precedent at the identical mechanism — a release-granularity
choice, not an architectural one.

## Milestone note

With this Release, SUB's own addressing-mode surface reaches 100%
completion — all ten mechanisms, every size, every direction that
exists on real hardware. This is the third multi-mnemonic `<ea>`
surface to close entirely in this milestone's history, after MOVE's
own (R0025-R0058) and ADD's own (R0059-R0086).
