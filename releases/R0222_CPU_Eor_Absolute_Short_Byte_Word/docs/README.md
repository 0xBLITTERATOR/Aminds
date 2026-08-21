# Docs — R0222

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows, with the same `0xF1FF` MASK shape
  R0221 introduced.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`write8`/`read16`/`write16` primitives, reused
  unchanged from R0212's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0018's own Dn,Dn byte/word finding.
- The no-base-register address computation is unchanged from R0221's
  own `.L` finding, simply narrowed to byte/word width — no new
  subsystem relationship or dispatch shape is introduced.
- "No A7 exception at either size, by construction" is reused
  unchanged from R0221's own finding.

**No genuinely new structural finding this Release** — R0222 combines
two already-proven idioms (R0221's own no-base-register address
computation, AND's/OR's own narrow-width write-direction idiom) rather
than introducing a new one, consistent with the pattern already
confirmed at every prior byte/word wave.

This Release closes EOR's own Absolute Short mechanism ENTIRELY — in
just two Releases (R0221-R0222), versus AND's/OR's own four apiece,
since EOR has no separate write-direction Release to split against.
EOR's own addressing-mode surface now has only ONE mechanism
remaining: Absolute Long.
