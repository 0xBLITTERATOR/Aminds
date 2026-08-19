# Docs — R0180

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`read16`/`write8`/`write16` primitives, reused
  unchanged from R0178's own write-direction Address Register Indirect
  finding, narrowed exactly as R0179's own byte/word read wave.
- OR's own defining forward-role (source Dn, destination `<ea>` for
  this direction), fixed-V/C-clear, X-untouched CCR shape is unchanged
  from R0016's/R0019's/R0178's own finding.

No genuinely new architectural pattern is introduced. This Release
completes Address Register Indirect at every size and direction — the
FIRST of OR's own ten mechanisms fully done.

See `specs/or_dn_ai_semantics_bw.md` for the full instruction-
semantics treatment.
