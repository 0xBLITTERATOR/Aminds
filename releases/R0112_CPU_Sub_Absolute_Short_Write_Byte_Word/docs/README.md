# Docs — R0112

## No new ADR

Reasoned fresh — the 111th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The Absolute Short address-computation formula and extension-word-
  first ordering are reused entirely unchanged from R0110's own
  finding.
- The narrow-width read-modify-write shape is reused entirely
  unchanged from R0090's own finding.

This Release's only genuinely new element is the DATA-FLOW-LEVEL
COMPOSITION of the narrow-width read-modify-write shape with the
no-base-register address computation — a combination of two
already-proven mechanisms, not a new subsystem relationship or
dispatch shape. No genuinely new architectural pattern is introduced.

## Milestone reached

With this Release, SUB's own Absolute Short mechanism reaches 100%
completion at all three sizes, both directions (R0109-R0112) — the
SIXTH of SUB's own ten addressing-mode mechanisms to reach that state,
mirroring ADD's own R0075-R0077 milestone.
