# Docs — R0088

## No new ADR

Reasoned fresh — the 87th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- The read-modify-write shape was already confirmed via direct
  Musashi source inspection at R0087's own Gate 0, not discovered
  fresh at this Release — this Release only implements what was
  already verified.
- ADR-0005 is unaffected — still just `am_memory_read32`/
  `am_memory_write32`, called once each, exactly as ADD's own R0060
  already established for this pattern.

No genuinely new architectural pattern is introduced. WITH THIS
RELEASE, SUB's own plain Address Register Indirect mechanism is 100%
complete at `.L` size, both directions — the first of SUB's own ten
mechanisms to reach that state.
