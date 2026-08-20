# Docs — R0208

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows (not four — there is no
  write-direction pair to add, since this mechanism has none at any
  size).
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read8`/`read16` primitives, reused unchanged
  from AND's own R0174 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0019's own finding; the two-sided
  partial-width idiom is unchanged from R0179's own finding; the
  base/index formula is unchanged from R0207's own finding.
- The "no write direction, by real hardware construction" finding is
  re-confirmed at byte/word sizes too, not newly discovered — the
  restriction is size-independent, first established for OR at this
  mechanism by R0207's own `.L`-direction finding.
- The "A7 not applicable to the base, applicable to the index" finding
  continues unchanged from R0207's own dedicated A7-as-index tests.

No genuinely new architectural pattern is introduced. This Release
closes OR's own PC-Relative Indexed mechanism entirely — the NINTH of
OR's own ten addressing-mode mechanisms to reach 100% completion at
every size, its own only direction.
