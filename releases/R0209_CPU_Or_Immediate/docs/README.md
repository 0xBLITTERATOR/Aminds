# Docs — R0209

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from AND's own R0175
  finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0177's own finding.
- The "no effective address, extension words ARE the value" pattern is
  reused unchanged from MOVE's own R0057/ADD's own R0085/AND's own
  R0175 finding.
- The "no write direction, for a genuinely different reason than
  either PC-relative mechanism" finding is re-verified fresh (not
  assumed) via direct inspection of AND's own R0175 finding and
  Musashi's own opcode table, and is documented here as a first-class
  fact: an immediate value has no address at all to write back to,
  not even semantically well-formed as a destination.
- The "A7 not applicable" finding reaches its simplest form yet — no
  register operand of any role whatsoever, not even an index.

No genuinely new architectural pattern is introduced, despite the
genuinely new single-fallible-operation handler shape. This Release
establishes OR's own tenth and final addressing-mode mechanism,
Immediate, permanently as a read-only mechanism.
