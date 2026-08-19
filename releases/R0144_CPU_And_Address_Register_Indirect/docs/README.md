# Docs — R0144

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`read_address_register` primitives, reused
  unchanged from ADD's own R0059/SUB's own R0087/CMP's own R0124
  Address Register Indirect finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's own finding; Address Register
  Indirect is an addressing-mode-level fact already proven by MOVE/
  ADD/SUB/CMP, reused directly.

No genuinely new architectural pattern is introduced. This Release
opens AND's own `<ea>` phase — the first Release in this phase since
CMP's own entire addressing-mode surface completed at R0143.
