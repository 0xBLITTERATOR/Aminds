# Docs — R0116

## No new ADR

Reasoned fresh — the 115th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The Absolute Long address-computation formula and address-word-
  first ordering are reused entirely unchanged from R0114's own
  finding.
- The narrow-width read-modify-write shape is reused entirely
  unchanged from R0090's own finding.

This Release's only genuinely new element is the DATA-FLOW-LEVEL
COMPOSITION of the narrow-width read-modify-write shape with the
no-base-register, no-sign-extension address computation — a
combination of two already-proven mechanisms, not a new subsystem
relationship or dispatch shape. No genuinely new architectural pattern
is introduced.

## Milestone reached

With this Release, SUB's own Absolute Long mechanism reaches 100%
completion at all three sizes, both directions (R0113-R0116) — the
SEVENTH of SUB's own ten addressing-mode mechanisms to reach that
state, mirroring ADD's own R0078-R0080 milestone (at a different
release granularity — ADD's own R0080 bundled all four byte/word forms
into one Release; SUB's own established convention splits every
byte/word wave into a separate read-direction and write-direction
Release, per the note in R0115's own `docs/README.md`).
