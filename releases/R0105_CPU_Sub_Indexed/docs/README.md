# Docs — R0105

## No new ADR

Reasoned fresh — the 104th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- The Indexed address-computation machinery (brief extension-word
  fetch plus three-term sum) is reused entirely unchanged from MOVE's
  own R0041 finding, already independently re-confirmed reusable
  across a mnemonic boundary once at ADD's own R0072, now confirmed a
  second time for SUB.
- The "`read_address_register` reused twice, for two different roles"
  finding is likewise reused unchanged from ADD's own R0072.

No genuinely new architectural pattern is introduced.
