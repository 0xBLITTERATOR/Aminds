# Docs — R0181

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`read_address_register`/`write_address_register`
  primitives, reused unchanged from AND's own R0148 Postincrement
  finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0177's own finding; Postincrement's
  own read-then-increment ordering is an addressing-mode-level fact
  already proven by MOVE/ADD/SUB/AND, reused directly.

No genuinely new architectural pattern is introduced. This Release
opens OR's own SECOND addressing-mode mechanism.

See `specs/or_pi_dn_semantics.md` for the full instruction-semantics
treatment.
