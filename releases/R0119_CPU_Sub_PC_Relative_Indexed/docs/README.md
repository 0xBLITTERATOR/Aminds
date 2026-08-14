# Docs — R0119

## No new ADR

Reasoned fresh — the 118th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives.
- Combining R0105's own index-decode machinery with R0117's own
  program-counter-as-base machinery is a data-flow-level composition
  of two ALREADY-PROVEN mechanisms, not a new subsystem relationship
  or dispatch shape — the same reasoning ADD's own R0083/MOVE's own
  R0055 doc comments already established.

No genuinely new architectural pattern is introduced. The "no write
direction" finding was independently re-confirmed for SUB via direct
Musashi inspection rather than assumed from ADD's own analogous
finding, consistent with this project's own discipline.
