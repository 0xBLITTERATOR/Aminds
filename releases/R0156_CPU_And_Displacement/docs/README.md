# Docs — R0156

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read32`/`read_address_register`
  primitives, reused unchanged from ADD's own R0069 Displacement
  finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding; Displacement's
  own extension-word-first ordering (with sign extension) is an
  addressing-mode-level fact already proven by MOVE/ADD/SUB/CMP,
  reused directly.

No genuinely new architectural pattern is introduced — the mechanism
itself (extension-word-first, two fallible reads) is not new to the
project, only new to AND. This Release opens AND's own FOURTH
addressing-mode mechanism.
