# Docs — R0220

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`write8`/`read16`/`write16` primitives, reused
  unchanged from R0212's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0018's own Dn,Dn byte/word finding.
- The brief-extension-word index-decode shape is unchanged from
  R0219's own `.L` finding, simply narrowed to byte/word width — no
  new subsystem relationship or dispatch shape is introduced.
- "No A7 exception at either size, at either role" is reused unchanged
  from R0219's own finding.

**No genuinely new structural finding this Release** — R0220 combines
two already-proven idioms (R0219's own brief-extension-word index-
decode shape, AND's/OR's own narrow-width write-direction idiom)
rather than introducing a new one, consistent with the pattern already
confirmed at every prior byte/word wave (R0212, R0214, R0216, R0218).

This Release closes EOR's own Indexed mechanism ENTIRELY — in just two
Releases (R0219-R0220), versus AND's/OR's own four apiece, since EOR
has no separate write-direction Release to split against.
