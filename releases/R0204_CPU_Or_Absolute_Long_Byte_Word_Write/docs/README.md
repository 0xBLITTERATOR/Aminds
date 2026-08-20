# Docs — R0204

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`am_memory_read16`/`am_memory_write16`/
  `am_memory_read8`/`am_memory_write8` primitives, reused unchanged
  from AND's own R0171 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0180's own finding; the
  extension-word-first read-modify-write ordering is unchanged from
  R0202's own finding; the no-base-register, single-32-bit-read,
  no-sign-extension address computation is unchanged from R0201's own
  finding.
- The "A7 not applicable by construction" finding and the "shared
  bounds check" finding are both re-confirmed for the WRITE direction
  at byte/word sizes too, not newly discovered.

No genuinely new architectural pattern is introduced. This Release
closes Absolute Long entirely — the SEVENTH of OR's own ten
addressing-mode mechanisms to reach 100% completion at every size and
direction.
