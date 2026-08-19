# Docs — R0152

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`read_address_register`/`write_address_register`
  primitives, reused unchanged from ADD's own `handle_add_l_pd_dn`
  Predecrement finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding. Predecrement's
  own decrement-then-read ordering is an addressing-mode-level fact
  already proven by MOVE/ADD/SUB/CMP, independently re-confirmed for
  AND rather than assumed to transfer automatically.

No genuinely new architectural pattern is introduced. This Release
opens AND's own THIRD addressing-mode mechanism.
