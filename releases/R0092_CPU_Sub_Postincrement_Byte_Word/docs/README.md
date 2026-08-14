# Docs — R0092

## No new ADR

Reasoned fresh — the 91st consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The A7 byte-size exception is reused/re-confirmed from MOVE's own
  R0031 finding (already reused once at ADD's own R0065), not a new
  pattern.
- The decision to scope this Release to the read direction only
  (rather than bundle both directions the way ADD's own R0065 did) is
  a Release-planning choice, not an architectural one — it does not
  require an ADR either way.

No genuinely new architectural pattern is introduced.
