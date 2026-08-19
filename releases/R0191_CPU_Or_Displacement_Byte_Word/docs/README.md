# Docs — R0191

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`am_memory_read16`/`read_address_register`
  primitives, reused unchanged from AND's own R0158 Displacement
  byte/word finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0179's own finding; the narrow-
  width read idiom is unchanged from R0179's own finding;
  Displacement's own extension-word-first address computation is an
  addressing-mode-level fact already proven by MOVE/ADD/SUB/AND,
  reused directly.

No genuinely new architectural pattern is introduced. This Release
closes Displacement's own byte/word wave, READ direction only
(mirroring AND's own R0158/R0159 split-by-direction convention at this
exact mechanism).
