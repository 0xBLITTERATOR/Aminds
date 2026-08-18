# Docs — R0141

## No new ADR

Reasoned fresh — the 18th consecutive Release reaching this conclusion
since R0123's own ADR-0008 reset the count:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`read16` primitives, reused unchanged from R0140's
  own PC-relative Indexed finding, narrowed exactly as R0125/R0127/
  R0129/R0131/R0133/R0135/R0137/R0139 each narrowed their own `.L`
  predecessor.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from R0124's/R0125's own finding; the combined
  index-decode/`pc+2`-base formula is an addressing-mode-level fact
  already proven by R0140, reused directly.

No genuinely new architectural pattern is introduced. This Release
closes CMP's own PC-relative Indexed mechanism — the NINTH of CMP's
own ten mechanisms to reach 100% completion.
