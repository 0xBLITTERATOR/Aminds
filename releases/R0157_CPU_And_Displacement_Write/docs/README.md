# Docs — R0157

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`am_memory_write32`/
  `read_address_register` primitives, reused unchanged from ADD's own
  R0070 Displacement write-direction finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0145's own finding; Displacement's
  own extension-word-first read-modify-write ordering is an
  addressing-mode-level fact already proven by ADD, reused directly.
  The THREE-fallible-operation count is new for AND specifically (not
  a new architectural pattern for the project as a whole — ADD/SUB/CMP
  already established it), so it is documented but does not itself
  warrant a new ADR.

No genuinely new architectural pattern is introduced. This Release
closes Displacement's own write direction, completing AND.L
(d16,An),Dn's own mechanism at `.L` size, both directions.
