# Docs — R0215

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`write32` primitives, reused unchanged from
  R0211's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0211's own Dn,(An) finding.
- The decrement-then-read-modify-write shape is a direct combination
  of two already-proven idioms (R0211's own read-modify-write-at-`<ea>`
  shape, AND's/OR's own decrement-before-access ordering) — not a new
  subsystem relationship or dispatch shape.
- The "A7 applicable at the destination role, alias decremented before
  access" finding is reused unchanged from every prior mnemonic's own
  Predecrement Release.

**No genuinely new structural finding this Release** — exactly as
anticipated (following the same pattern confirmed at Postincrement,
R0213), this Release is a mechanical combination of two already-proven
idioms, not a new one.

This Release opens EOR's own Predecrement mechanism at `.L` size.
