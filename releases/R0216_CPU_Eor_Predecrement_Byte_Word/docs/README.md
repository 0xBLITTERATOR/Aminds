# Docs — R0216

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`write8`/`read16`/`write16` primitives, reused
  unchanged from R0212's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0018's own Dn,Dn byte/word finding.
- The decrement-then-read-modify-write shape is unchanged from R0215's
  own `.L` finding, simply narrowed to byte/word width — no new
  subsystem relationship or dispatch shape is introduced.
- The A7 stack-alignment exception reuses `predecrement_byte_amount`
  unchanged from MOVE's own R0033 introduction of that helper — this
  is the first EOR Predecrement Release where the exception has any
  observable effect, but the mechanism itself is not new.

**No genuinely new structural finding this Release** — R0216 combines
two already-proven idioms (R0215's own decrement-then-read-modify-
write shape, AND's/OR's own narrow-width write-direction idiom
including the A7 exception) rather than introducing a new one,
consistent with the pattern already confirmed at Postincrement
(R0213-R0214).

This Release closes EOR's own Predecrement mechanism ENTIRELY — in
just two Releases (R0215-R0216), versus AND's/OR's own four apiece,
since EOR has no separate write-direction Release to split against.
