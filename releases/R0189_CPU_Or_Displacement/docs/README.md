# Docs — R0189

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`read_address_register`
  primitives, reused unchanged from AND's own `handle_and_l_di_dn`
  Displacement finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0177's own finding. Displacement's
  own extension-word-first address computation (with sign extension)
  is an addressing-mode-level fact already proven by MOVE/ADD/SUB/CMP/
  AND, reused directly for OR's own first extension-word mechanism.

No genuinely new architectural pattern is introduced. This Release
opens OR's own FOURTH addressing-mode mechanism.
