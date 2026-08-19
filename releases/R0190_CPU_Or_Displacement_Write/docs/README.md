# Docs — R0190

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`am_memory_write32`/
  `read_address_register` primitives, reused unchanged from AND's own
  `handle_and_l_dn_di` Displacement write-direction finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0178's own finding. Displacement's
  own extension-word-first read-modify-write ordering is an
  addressing-mode-level fact already proven by MOVE/ADD/SUB/AND,
  reused directly.

No genuinely new architectural pattern is introduced. This Release
closes OR's own Displacement mechanism at `.L` size, both directions
(byte/word wave still outstanding).
