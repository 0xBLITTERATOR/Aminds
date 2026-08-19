# Docs — R0196

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read8`/`am_memory_write8`/
  `am_memory_write16`/`read_address_register` primitives, reused
  unchanged from AND's own R0163 Indexed byte/word-write finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0180's own finding; Indexed's own
  brief-extension-word index-decode formula is unchanged from R0193's
  own finding; the extension-word-first three-fallible-operation
  read-modify-write ordering is unchanged from R0192's own finding.
- The "no A7 exception at either size or role" finding is re-confirmed
  for the WRITE direction, not newly discovered — first established
  for OR at Indexed by R0195's own READ-direction finding, and
  directly per AND's own R0163 precedent.

No genuinely new architectural pattern is introduced. This Release
closes Indexed's own byte/word wave at every direction, completing
OR's own Indexed mechanism at every size and direction — the FIFTH of
OR's own ten mechanisms to reach that full state.
