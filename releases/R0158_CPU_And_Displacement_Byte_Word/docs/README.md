# Docs — R0158

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`am_memory_read16`/`read_address_register`
  primitives, reused unchanged from ADD's own R0071 Displacement
  byte/word finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0146's own finding; the narrow-
  width read idiom is unchanged from R0146's own finding;
  Displacement's own extension-word-first ordering is unchanged from
  R0156's own finding. No A7 exception at either size, since
  Displacement has no auto-modify side effect — explicitly
  re-confirmed rather than silently assumed.

No genuinely new architectural pattern is introduced. This Release
closes Displacement's own byte/word wave, READ direction only
(mirroring AND's own R0146/R0147, R0150/R0151, R0154/R0155
split-by-direction convention, rather than ADD's own R0071
single-Release bundling of all four byte/word forms).
