# Docs — R0213

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`write32` primitives, reused unchanged from
  R0211's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0211's own Dn,(An) finding.
- The read-modify-write-then-increment shape is a direct combination
  of two already-proven idioms (R0211's own read-modify-write-at-`<ea>`
  shape, AND's/OR's own auto-increment-after-write ordering) — not a
  new subsystem relationship or dispatch shape.
- The "A7 applicable at the destination role, alias incremented on
  success" finding is reused unchanged from every prior mnemonic's own
  Postincrement Release.

**No genuinely new structural finding this Release** — exactly as
anticipated at R0211's own Gate 0, this Release is a mechanical
combination of two already-proven idioms, not a new one.

This Release opens EOR's own Postincrement mechanism at `.L` size.
