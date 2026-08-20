# Docs — R0206

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows (not four — there is no
  write-direction pair to add, since this mechanism has none at any
  size).
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`read16` primitives, reused unchanged from R0179's
  own finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0019's own finding; the two-sided
  partial-width idiom is unchanged from R0179's own finding; the
  PC-relative base formula (`pc+2`) is unchanged from R0205's own
  finding.
- The "no write direction, by real hardware construction" finding is
  re-confirmed at byte/word sizes too, not newly discovered — the
  restriction is size-independent, first established for OR at this
  mechanism by R0205's own `.L`-direction finding.
- The "A7 not applicable" finding continues unchanged from R0205's own
  finding — no An/Dn register operand of any kind at all.

No genuinely new architectural pattern is introduced. This Release
closes OR's own PC-Relative Displacement mechanism entirely — the
EIGHTH of OR's own ten addressing-mode mechanisms to reach 100%
completion at every size, its own only direction. Unlike AND's own
R0172-R0173 transition (which skipped this byte/word wave — see the
Known Architectural Gaps Registry in `CPU_MILESTONE_STATE.md`), OR
correctly follows ADD's/SUB's/CMP's own established precedent.
