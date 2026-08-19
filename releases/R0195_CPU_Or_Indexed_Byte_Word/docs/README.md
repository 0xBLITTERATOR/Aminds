# Docs — R0195

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read8`/`read_address_register`
  primitives, reused unchanged from AND's own R0162 Indexed
  byte/word-read finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0179's own finding; Indexed's own
  brief-extension-word index-decode formula is unchanged from R0193's
  own finding; the two-sided partial-width idiom is unchanged from
  R0179's own finding.
- The "no A7 byte-size exception at either size or role" finding is
  re-confirmed, not newly discovered — first established for OR at
  Indexed by R0193/R0194's own "not applicable to the base role"
  finding, and directly per AND's own R0162 precedent for the byte-
  size exception specifically.

No genuinely new architectural pattern is introduced.
