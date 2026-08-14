# Docs — R0099

## No new ADR

Reasoned fresh — the 98th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- The Displacement address-computation machinery (extension-word fetch
  plus sign-extension plus base-register addition) is reused entirely
  unchanged from MOVE's own R0037 finding, already independently
  re-confirmed reusable across a mnemonic boundary once at ADD's own
  R0069, now confirmed a second time for SUB.
- The two-sequential-fallible-read failure shape is reused unchanged
  from ADD's own R0069/MOVE's own R0037 finding.

No genuinely new architectural pattern is introduced.
