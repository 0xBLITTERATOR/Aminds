# Docs — R0153

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_write32`/`read_address_register`/
  `write_address_register` primitives, reused unchanged from ADD's
  own `handle_add_l_dn_pd` Predecrement write-direction finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0145's own finding. Predecrement's
  own decrement-then-read-modify-write ordering is an addressing-
  mode-level fact already proven by ADD, independently re-confirmed
  for AND rather than assumed to transfer automatically.

No genuinely new architectural pattern is introduced. This Release
closes both directions of AND's own Predecrement mechanism at `.L`
size — the byte/word wave remains outstanding.
