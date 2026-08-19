# Docs — R0198

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`am_memory_write32`
  primitives, reused unchanged from AND's own R0165 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0178's own finding; the extension-
  word-first read-modify-write ordering is unchanged from R0190's own
  finding; the no-base-register address computation is unchanged from
  R0197's own finding.
- The "A7 not applicable by construction" finding is re-confirmed for
  the WRITE direction, not newly discovered — first established for
  OR at Absolute Short by R0197's own READ-direction finding.

No genuinely new architectural pattern is introduced. This Release
closes Absolute Short's own write direction, completing OR.L
(xxx).W,Dn's own mechanism at `.L` size, both directions.
