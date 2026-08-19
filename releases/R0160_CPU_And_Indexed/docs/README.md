# Docs — R0160

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`read_address_register`
  primitives, reused unchanged from ADD's own R0072 Indexed finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding; Indexed's own
  brief-extension-word index-decode formula is unchanged from MOVE's
  own R0041/ADD's own R0072 finding.

No genuinely new architectural pattern is introduced. This Release
opens AND's own FIFTH addressing-mode mechanism.
