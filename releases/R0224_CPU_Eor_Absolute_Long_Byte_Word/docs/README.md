# Docs — R0224

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows, with the same `0xF1FF` MASK shape
  R0221-R0223 established.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`read8`/`write8`/`read16`/`write16` primitives,
  reused unchanged.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0018's own Dn,Dn byte/word finding.
- The single-32-bit-read no-sign-extension address computation is
  unchanged from R0223's own `.L` finding, simply narrowed to
  byte/word width — no new subsystem relationship or dispatch shape is
  introduced.
- "No A7 exception, no sign-extension, at either size" is reused
  unchanged from R0223's own finding.

**No genuinely new structural finding this Release** — R0224 combines
two already-proven idioms (R0223's own single-32-bit-read address
computation, AND's/OR's own narrow-width write-direction idiom) rather
than introducing a new one, consistent with the pattern already
confirmed at every prior byte/word wave (R0212, R0214, R0216, R0218,
R0220, R0222).

**This Release closes EOR's own entire addressing-mode surface** — the
SIXTH of the CPU Architecture milestone's own multi-mnemonic `<ea>`
surfaces to close entirely, after MOVE (R0025-R0058), ADD
(R0059-R0086), SUB (R0087-R0122), AND (R0144-R0176), and OR
(R0177-R0210). EOR's own `<ea>` phase ran R0211-R0224 (14 Releases
total), closing at SEVEN mechanisms rather than the TEN every other
data-manipulation mnemonic needed — a structural finding confirmed via
genuine Gate 0 Musashi source-code research at R0211's own opening
(EOR's `<ea>` form is always read-modify-write, with PC-relative and
Immediate forms permanently invalid as destinations on real MC68000
hardware), and correctly predicted to hold throughout the entire
phase, closing in exactly half the Releases AND's/OR's own equivalent
mechanisms needed at every shared mechanism.
