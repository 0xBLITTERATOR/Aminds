# Docs — R0086

## No new ADR

Reasoned fresh — the 85th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The byte-size quirk (16-bit read masked to the low byte) is reused
  directly from MOVE's own R0058 finding, re-verified rather than
  re-derived — instruction semantics specific to how real MC68000
  hardware fetches extension words, not a new CPU-Memory interaction
  shape (ADR-0005, still just `am_memory_read16`).

No genuinely new architectural pattern is introduced. With this
Release, ADD's own entire addressing-mode surface reaches 100%
completion at every size — a milestone marked explicitly in
`CPU_MILESTONE_STATE.md`, not requiring any new ADR.
