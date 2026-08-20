# Docs — R0212

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`write8`/`read16`/`write16` primitives, reused
  unchanged from AND's/OR's own equivalent byte/word Address Register
  Indirect finding (R0146/R0179).
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0018's own Dn,Dn byte/word finding.
- The read-modify-write-at-`<ea>` shape is unchanged from R0211's own
  `.L` finding, simply narrowed to byte/word width — no new subsystem
  relationship or dispatch shape is introduced.
- The "A7 applicable at the destination role, not applicable to the
  auto-modify side effect" finding is reused unchanged from every
  prior mnemonic's own Address Register Indirect Release, split per
  privilege mode across the two new sizes per this project's own
  established practice (first used at OR's own R0180).

**No genuinely new structural finding this Release** — R0212 combines
two already-proven idioms (R0211's own read-modify-write shape,
AND's/OR's own narrow-width partial-write idiom) rather than
introducing a new one, consistent with the Gate 0 research performed
at R0211 predicting exactly this shape for the byte/word wave.

This Release closes EOR's own Address Register Indirect mechanism
ENTIRELY — in just two Releases (R0211-R0212), versus AND's/OR's own
four apiece, since EOR has no separate write-direction Release to
split against.
