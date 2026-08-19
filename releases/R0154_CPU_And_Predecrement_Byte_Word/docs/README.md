# Docs — R0154

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`am_memory_read16`/`read_address_register`/
  `write_address_register`/`predecrement_byte_amount` primitives,
  reused unchanged from ADD's own R0068 Predecrement byte/word
  finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0146's own finding; the narrow-
  width read idiom is unchanged from R0146's own finding;
  Predecrement's own decrement-then-read ordering (including the A7
  byte-size stack-alignment exception) is an addressing-mode-level
  fact already proven by MOVE/ADD, independently re-confirmed for AND
  at this Release specifically (the first to actually exercise the
  exception for AND).

No genuinely new architectural pattern is introduced. This Release
closes Predecrement's own byte/word wave, READ direction only
(mirroring AND's own R0146/R0147, R0150/R0151 split-by-direction
convention, rather than ADD's own R0068 single-Release bundling of
both directions).
