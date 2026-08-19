# Docs — R0194

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`am_memory_write32`/
  `read_address_register` primitives, reused unchanged from AND's own
  R0161 Indexed write-direction finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0178's own finding; Indexed's own
  brief-extension-word index-decode formula is unchanged from R0193's
  own finding; the extension-word-first read-modify-write ordering is
  unchanged from R0190's own finding.

No genuinely new architectural pattern is introduced. This Release
closes Indexed's own write direction, completing OR.L (d8,An,Xn),Dn's
own mechanism at `.L` size, both directions.
