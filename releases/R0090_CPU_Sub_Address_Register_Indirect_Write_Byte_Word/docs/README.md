# Docs — R0090

## No new ADR

Reasoned fresh — the 89th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The narrow read-modify-write shape is reused/re-confirmed from
  R0088's own `.L` finding and ADD's own R0062 precedent, not a new
  pattern.

No genuinely new architectural pattern is introduced. WITH THIS
RELEASE, SUB's own plain Address Register Indirect mechanism is 100%
complete — the first of SUB's own ten mechanisms to reach that state.
