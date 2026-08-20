# Docs — R0201

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from AND's own R0168
  finding (single 32-bit big-endian read, not two 16-bit reads
  assembled by hand).
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0177's own finding.
- The `pc += 6` advancement amount is new for OR but not a new
  architectural pattern — already established by MOVE's own R0049/
  ADD's own R0078/AND's own R0168.

No genuinely new architectural pattern is introduced. This Release
opens OR's own seventh addressing-mode mechanism, Absolute Long, at
`.L` size, read direction only.
