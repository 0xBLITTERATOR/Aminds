# Docs — R0170

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_read8`/`am_memory_read16` primitives,
  reused unchanged from ADD's own R0079-R0080 finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0146's own finding; the two-sided
  partial-width idiom is unchanged from R0146's own finding; the
  single-32-bit-read, no-sign-extension address computation is
  unchanged from R0168's own finding.
- The "A7 not applicable by construction" finding is re-confirmed at
  byte/word sizes too, not newly discovered — first established for
  AND at Absolute Long by R0168's own `.L`-direction finding.

No genuinely new architectural pattern is introduced. This Release
opens Absolute Long's own byte/word wave, READ direction. This is the
twenty-seventh consecutive Release in AND's own fresh sub-streak (47th
overall since R0123's own ADR-0008) to reach this conclusion.
