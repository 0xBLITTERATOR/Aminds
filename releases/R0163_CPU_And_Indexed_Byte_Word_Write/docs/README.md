# Docs — R0163

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read8`/`am_memory_write8`/
  `am_memory_write16`/`read_address_register` primitives, reused
  unchanged from ADD's own R0074 Indexed byte/word-write finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0147's own finding; Indexed's own
  brief-extension-word index-decode formula is unchanged from R0160's
  own finding; the extension-word-first three-fallible-operation
  read-modify-write ordering is unchanged from R0159's own finding.
- The "no A7 exception at either size or role" finding is re-confirmed
  for the WRITE direction, not newly discovered — first established
  for AND at Indexed by R0162's own READ-direction finding, and
  directly per ADD's own R0074 precedent.

No genuinely new architectural pattern is introduced. This Release
closes Indexed's own byte/word wave at every direction, completing
AND's own Indexed mechanism at every size and direction — the FIFTH of
AND's own ten mechanisms to reach that full state. This is the
twentieth consecutive Release in AND's own fresh sub-streak (40th
overall since R0123's own ADR-0008) to reach this conclusion.
