# Docs — R0148

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`read_address_register`/`write_address_register`
  primitives, reused unchanged from ADD's own R0063/SUB's own R0091
  Postincrement finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding; Postincrement's
  own read-then-increment ordering is an addressing-mode-level fact
  already proven by MOVE/ADD/SUB, reused directly.

No genuinely new architectural pattern is introduced. This Release
opens AND's own SECOND addressing-mode mechanism.
