# Docs — R0159

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`am_memory_read16`/`am_memory_write8`/
  `am_memory_write16`/`read_address_register` primitives, reused
  unchanged from ADD's own R0071 Displacement byte/word write-
  direction finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0147's own finding; the narrow-
  width read-modify-write idiom is unchanged from R0147's own finding;
  Displacement's own extension-word-first ordering is unchanged from
  R0157's own finding. No A7 exception at either size, independently
  re-confirmed for the write direction.

No genuinely new architectural pattern is introduced. This Release
closes Displacement's own byte/word wave, WRITE direction, completing
AND's own Displacement mechanism at every size and direction (the
FOURTH of AND's own ten mechanisms to reach that full state).
