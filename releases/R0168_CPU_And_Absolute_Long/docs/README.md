# Docs — R0168

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from ADD's own R0078
  finding (single 32-bit big-endian read, not two 16-bit reads
  assembled by hand).
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding.
- The `pc += 6` advancement amount is new for AND but not a new
  architectural pattern — already established by MOVE's own R0049/
  ADD's own R0078.

No genuinely new architectural pattern is introduced. This Release
opens AND's own seventh addressing-mode mechanism, Absolute Long, at
`.L` size, read direction only. This is the twenty-fifth consecutive
Release in AND's own fresh sub-streak (45th overall since R0123's own
ADR-0008) to reach this conclusion.
