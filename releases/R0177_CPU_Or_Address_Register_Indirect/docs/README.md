# Docs — R0177

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`read_address_register` primitives, reused
  unchanged from ADD's own R0059/SUB's own R0087/CMP's own R0124/AND's
  own R0144 Address Register Indirect finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's own finding, identical to AND's own
  finding (both are logical, not arithmetic, mnemonics); Address
  Register Indirect is an addressing-mode-level fact already proven by
  MOVE/ADD/SUB/CMP/AND, reused directly.

No genuinely new architectural pattern is introduced. This Release
opens OR's own `<ea>` phase — the first Release in this phase since
AND's own entire addressing-mode surface completed at R0176.

See `specs/or_ai_dn_semantics.md` for the full instruction-semantics
treatment.
