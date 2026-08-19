# Docs — R0164

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row. A mode whose own low 3 bits happen to
  be fixed rather than wildcarded is still exactly one row, decoded
  exactly like every other row, per ADD's own R0075 finding.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32` primitives, reused unchanged
  from ADD's own R0075 Absolute Short finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding.
- The new mask shape (`0xF1FF` instead of `0xF1F8`) is not a new
  architectural pattern — it is a direct, re-verified reapplication of
  MOVE's own R0045/ADD's own R0075 finding that mode-`111`'s own low 3
  bits are a fixed sub-mode selector, not a wildcarded register field.

No genuinely new architectural pattern is introduced. This Release
opens AND's own sixth addressing-mode mechanism, Absolute Short, at
`.L` size, read direction only. This is the twenty-first consecutive
Release in AND's own fresh sub-streak (41st overall since R0123's own
ADR-0008) to reach this conclusion.
