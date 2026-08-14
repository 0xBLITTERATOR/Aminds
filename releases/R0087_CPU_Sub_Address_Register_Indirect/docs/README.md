# Docs — R0087

## No new ADR

Reasoned fresh — the 86th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- The address-computation machinery is reused entirely unchanged from
  MOVE's own R0025 (already independently re-confirmed reusable
  across a mnemonic boundary once at ADD's own R0059, now confirmed a
  second time for SUB).
- A NEW MNEMONIC combined with an ALREADY-PROVEN addressing mechanism
  is a data-flow-level composition (address-computation machinery +
  SUB's own CCR formula), not a new subsystem relationship or dispatch
  shape.

No genuinely new architectural pattern is introduced. This Release
opens the CPU Architecture milestone's own next major phase
(SUB/CMP/AND/OR/EOR's own `<ea>` support), which `CPU_MILESTONE_STATE.md`
tracks explicitly, but the opening of a new phase does not itself
require a new ADR — only a genuinely new architectural pattern would.
