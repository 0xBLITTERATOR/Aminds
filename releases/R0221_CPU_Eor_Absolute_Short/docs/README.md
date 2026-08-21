# Docs — R0221

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row, with its own new `0xF1FF` MASK shape.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32`/`write32` primitives, reused unchanged
  from AND's/OR's own equivalent Absolute Short finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0211's own Dn,(An) finding.
- The no-base-register address computation is a data-flow-level reuse
  of AND's own already-proven Absolute Short mechanism, not a new
  subsystem relationship or dispatch shape.
- "A7 NOT APPLICABLE by construction" is a genuinely new REASON for
  EOR (the first two EOR mechanisms to lack A7 aliasing did so because
  of "no auto-modify"; this one is different — no register operand
  exists at all) but not a new MECHANISM — reused from AND's own
  R0164/R0165 finding.

**Genuinely new structural finding, documented here rather than
assumed:** this is the first EOR addressing-mode row whose own MASK is
`0xF1FF` rather than `0xF1F8` — mode 111's own low 3 bits are a fixed
sub-mode selector, not a wildcarded register field. This was
independently re-confirmed via direct inspection of AND's own R0164/
R0165 finding before any code was written, not assumed to follow the
established `0xF1F8` pattern merely because every prior EOR mechanism
used it.

This Release opens EOR's own Absolute Short mechanism at `.L` size —
the FIRST EOR mechanism living in MC68000 addressing mode 111.
