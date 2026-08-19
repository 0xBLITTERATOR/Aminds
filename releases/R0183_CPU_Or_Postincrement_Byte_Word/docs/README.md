# Docs — R0183

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`am_memory_read16`/`read_address_register`/
  `write_address_register`/`postincrement_byte_amount` primitives,
  reused unchanged from AND's own R0150 Postincrement byte/word
  finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0179's own finding; the narrow-
  width read idiom is unchanged from R0179's own finding;
  Postincrement's own read-then-increment ordering (including the A7
  byte-size stack-alignment exception) is an addressing-mode-level
  fact already proven by MOVE/ADD/SUB/AND, reused directly.

No genuinely new architectural pattern is introduced. This Release
closes Postincrement's own byte/word wave, READ direction only
(mirroring AND's own R0150/R0151 split-by-direction convention at this
exact mechanism).

See `specs/or_pi_dn_semantics_bw.md` for the full instruction-semantics
treatment.
