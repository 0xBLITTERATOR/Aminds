# Docs — R0098

## No new ADR

Reasoned fresh — the 97th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The write-back-only-on-success ordering is reused entirely unchanged
  from R0096's own `.L`-size write-direction finding.
- The genuine narrow read-modify-write shape is reused entirely
  unchanged from R0090's own byte/word write-direction finding for
  plain indirect.
- The A7 byte-size predecrement exception is reused entirely unchanged
  from MOVE's own R0035 finding, re-confirmed for the write direction
  the same way R0094 already re-confirmed it for postincrement's own
  write direction.

No genuinely new architectural pattern is introduced. With this
Release, SUB's own Predecrement mechanism reaches full completion —
the THIRD of SUB's own ten mechanisms to do so.
