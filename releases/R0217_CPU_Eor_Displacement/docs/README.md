# Docs — R0217

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32`/`write32` primitives, reused unchanged
  from AND's/OR's own equivalent Displacement finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0211's own Dn,(An) finding.
- The extension-word-first three-operation shape is a data-flow-level
  reuse of AND's/OR's own already-proven Displacement mechanism, not a
  new subsystem relationship or dispatch shape — even though the
  fallible-operation COUNT is new for EOR (three, not two), the
  ORDERING pattern itself was already established by AND/OR.
- "No A7 exception" is reused unchanged from every prior mnemonic's
  own Displacement Release (no auto-modify side effect exists at this
  mechanism at all).

**No genuinely new structural finding this Release beyond the
fallible-operation count** — the count itself (three, not two) is
worth flagging explicitly since it is EOR's own first departure from
R0211's established two-operation shape, but the underlying mechanism
(extension-word-first ordering) was already fully proven by AND's/
OR's own equivalent Release, not discovered fresh here.

This Release opens EOR's own Displacement mechanism at `.L` size.
