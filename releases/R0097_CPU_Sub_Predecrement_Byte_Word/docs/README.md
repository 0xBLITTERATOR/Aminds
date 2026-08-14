# Docs — R0097

## No new ADR

Reasoned fresh — the 96th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The decrement-before-access ordering is reused entirely unchanged
  from R0095's own `.L`-size finding.
- The A7 byte-size predecrement exception is reused entirely unchanged
  from MOVE's own R0035 finding (already re-confirmed at ADD's own
  R0068) — re-confirmed for SUB here as a data-flow-level application
  of an already-proven mechanism, not a new architectural pattern.

No genuinely new architectural pattern is introduced.
