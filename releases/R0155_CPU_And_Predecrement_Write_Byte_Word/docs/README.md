# Docs — R0155

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read8`/`am_memory_read16`/`am_memory_write8`/
  `am_memory_write16`/`read_address_register`/`write_address_register`/
  `predecrement_byte_amount` primitives, reused unchanged from ADD's
  own R0068 Predecrement byte/word write-direction finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0147's own finding; the narrow-
  width read-modify-write idiom is unchanged from R0147's own finding;
  Predecrement's own decrement-then-read-modify-write ordering
  (including the A7 byte-size stack-alignment exception, now
  re-confirmed at the write direction too) is an addressing-mode-level
  fact already proven by MOVE/ADD, reused directly.

No genuinely new architectural pattern is introduced. This Release
closes Predecrement's own byte/word wave, WRITE direction, completing
AND's own Predecrement mechanism at every size and direction (the
THIRD of AND's own ten mechanisms to reach that full state).
