# Docs — R0108

## No new ADR

Reasoned fresh — the 107th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The Indexed address-computation machinery (brief extension-word
  fetch plus three-term sum) and the extension-word-first ordering are
  reused entirely unchanged from R0105's/R0106's own findings.
- The narrow-width read-modify-write shape is reused entirely
  unchanged from R0090's own finding.
- The "`read_address_register` reused twice, for two different roles"
  finding is likewise reused unchanged.

This Release's only genuinely new element is the DATA-FLOW-LEVEL
COMPOSITION of the narrow-width read-modify-write shape with the
brief-extension-word-first ordering — a combination of two
already-proven mechanisms, not a new subsystem relationship or
dispatch shape. No genuinely new architectural pattern is introduced.

## Milestone reached

With this Release, SUB's own Indexed mechanism reaches 100% completion
at all three sizes, both directions (R0105-R0108) — the FIFTH of SUB's
own ten addressing-mode mechanisms to reach that state, mirroring
ADD's own R0072-R0074 milestone (though at a different release
granularity — see R0107's own `docs/README.md` for the granularity
note).
