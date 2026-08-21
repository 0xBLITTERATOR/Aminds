# Docs — R0223

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`write32` primitives, reused unchanged from
  R0211's own finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0211's own Dn,(An) finding.
- The single-32-bit-read no-sign-extension address computation is a
  data-flow-level reuse of AND's own already-proven Absolute Long
  mechanism, not a new subsystem relationship or dispatch shape.
- "A7 NOT APPLICABLE by construction" is reused unchanged from R0221's
  own finding.
- `pc += 6` is a new NUMERIC VALUE for EOR (never used before) but not
  a new MECHANISM — it is the same "opcode word plus N extension
  bytes" pattern every prior EOR Release used, just with N=4 instead
  of N=0/2.

**No genuinely new structural finding this Release** — R0223 combines
two already-proven idioms (the read-modify-write-at-`<ea>` shape
established at R0211, AND's own single-32-bit-read address
computation) rather than introducing a new one.

This Release opens EOR's own Absolute Long mechanism at `.L` size —
the FINAL of EOR's own seven addressing-mode mechanisms to open. Only
its own byte/word wave (R0224, expected) remains before EOR's own
entire addressing-mode surface reaches 100% completion.
