# Docs — R0179

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`read16` primitives, reused unchanged from R0177's
  own Address Register Indirect finding, narrowed exactly as R0019's
  own two-sided partial-width idiom.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0019's/R0177's own finding.

No genuinely new architectural pattern is introduced. This Release
closes Address Register Indirect's own byte/word wave, READ direction.

See `specs/or_ai_dn_semantics_bw.md` for the full instruction-
semantics treatment.
