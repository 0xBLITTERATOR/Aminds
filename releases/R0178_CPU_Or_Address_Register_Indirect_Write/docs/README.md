# Docs — R0178

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_write32`/`read_address_register`
  primitives, reused unchanged from ADD's own R0060/SUB's own R0088
  write-direction Address Register Indirect finding.
- OR's own defining forward-role (source Dn, destination `<ea>` for
  this direction), fixed-V/C-clear, X-untouched CCR shape is unchanged
  from R0016's/R0177's own finding, identical to AND's own finding
  (both are logical, not arithmetic, mnemonics); read-modify-write is
  an addressing-mode-level fact already proven by ADD/SUB/AND, reused
  directly.

No genuinely new architectural pattern is introduced. This Release
closes OR's own Address Register Indirect mechanism — both directions
now complete, the FIRST of OR's own ten mechanisms.

See `specs/or_dn_ai_semantics.md` for the full instruction-semantics
treatment.
