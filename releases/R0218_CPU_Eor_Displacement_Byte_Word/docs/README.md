# Docs — R0218

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`write8`/`read16`/`write16` primitives, reused
  unchanged from R0212's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0018's own Dn,Dn byte/word finding.
- The extension-word-first three-operation shape is unchanged from
  R0217's own `.L` finding, simply narrowed to byte/word width — no
  new subsystem relationship or dispatch shape is introduced.
- "No A7 exception at either size" is reused unchanged from R0217's
  own finding (Displacement has no auto-modify side effect at all).

**No genuinely new structural finding this Release** — R0218 combines
two already-proven idioms (R0217's own three-fallible-operation
extension-word-first shape, AND's/OR's own narrow-width write-
direction idiom) rather than introducing a new one, consistent with
the pattern already confirmed at Postincrement (R0213-R0214) and
Predecrement (R0215-R0216).

This Release closes EOR's own Displacement mechanism ENTIRELY — in
just two Releases (R0217-R0218), versus AND's/OR's own four apiece,
since EOR has no separate write-direction Release to split against.
