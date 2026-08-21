# Docs — R0219

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32`/`write32` primitives, reused unchanged
  from R0217's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0211's own Dn,(An) finding.
- The brief-extension-word index-decode formula is a data-flow-level
  reuse of AND's own already-proven Indexed mechanism, not a new
  subsystem relationship or dispatch shape.
- The "A7 applicable independently at both the base role and the
  index role" finding is reused unchanged from every prior mnemonic's
  own Indexed Release, but explicitly re-confirmed for EOR's own
  reversed-role write-back direction rather than assumed to transfer.

**No genuinely new structural finding this Release** — R0219 combines
two already-proven idioms (R0217's own extension-word-first three-
operation shape, AND's own brief-extension-word index decode) rather
than introducing a new one.

This Release opens EOR's own Indexed mechanism at `.L` size.
