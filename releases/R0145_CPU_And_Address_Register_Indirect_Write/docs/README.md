# Docs — R0145

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_write32`/`read_address_register`
  primitives, reused unchanged from ADD's own R0060/SUB's own R0088
  write-direction Address Register Indirect finding.
- AND's own defining forward-role (source Dn, destination `<ea>` for
  this direction), fixed-V/C-clear, X-untouched CCR shape is unchanged
  from R0016's/R0144's own finding; read-modify-write is an
  addressing-mode-level fact already proven by ADD/SUB, reused
  directly.

No genuinely new architectural pattern is introduced. This Release
closes AND's own Address Register Indirect mechanism — both
directions now complete, the FIRST of AND's own ten mechanisms.
