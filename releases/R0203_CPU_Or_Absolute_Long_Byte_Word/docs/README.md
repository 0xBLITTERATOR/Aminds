# Docs — R0203

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_read16`/`am_memory_read8` primitives,
  reused unchanged from AND's own R0170 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0179's own finding; the two-sided
  partial-width idiom is unchanged from R0179's own finding; the
  no-base-register, single-32-bit-read, no-sign-extension address
  computation is unchanged from R0201's own finding.
- The "A7 not applicable by construction" finding is re-confirmed at
  byte/word sizes too, not newly discovered — first established for
  OR at Absolute Long by R0201's own `.L`-direction finding.

No genuinely new architectural pattern is introduced. This Release
opens Absolute Long's own byte/word wave, READ direction.
