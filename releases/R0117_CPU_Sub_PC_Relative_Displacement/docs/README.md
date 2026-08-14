# Docs — R0117

## No new ADR

Reasoned fresh — the 116th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives.
- Using `cpu->pc` itself as an address-computation input is
  instruction semantics, not a new CPU-Memory interaction shape — the
  same reasoning ADD's own R0081/MOVE's own R0053 doc comments already
  established.

No genuinely new architectural pattern is introduced. The "no write
direction" finding was independently re-confirmed for SUB via direct
Musashi inspection rather than assumed from ADD's own analogous
finding, consistent with this project's own discipline of
re-verifying instruction-specific facts per mnemonic even when the
addressing-mode-level facts (the `pc+2`-as-base formula itself) are
safely reused across mnemonic boundaries.
