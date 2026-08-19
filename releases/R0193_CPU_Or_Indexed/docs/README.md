# Docs — R0193

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`read_address_register`
  primitives, reused unchanged from AND's own R0160 Indexed finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0177's own finding; Indexed's own
  brief-extension-word index-decode formula is unchanged from MOVE's
  own R0041/ADD's own R0072/AND's own R0160 finding.

No genuinely new architectural pattern is introduced. This Release
opens OR's own FIFTH addressing-mode mechanism.
