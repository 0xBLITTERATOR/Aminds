# Docs — R0171

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_read8`/`am_memory_write8`/
  `am_memory_read16`/`am_memory_write16` primitives, reused unchanged
  from ADD's own R0079-R0080 finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0147's own finding; the extension-
  word-first read-modify-write ordering is unchanged from R0169's own
  finding; the single-32-bit-read, no-sign-extension address
  computation is unchanged from R0168's own finding.
- The "A7 not applicable by construction" finding is re-confirmed for
  the WRITE direction at byte/word sizes too, not newly discovered.

No genuinely new architectural pattern is introduced. This Release
closes Absolute Long's own byte/word wave at every direction,
completing AND's own Absolute Long mechanism at every size and
direction — the SEVENTH of AND's own ten mechanisms to reach that full
state. This is the twenty-eighth consecutive Release in AND's own
fresh sub-streak (48th overall since R0123's own ADR-0008) to reach
this conclusion.
