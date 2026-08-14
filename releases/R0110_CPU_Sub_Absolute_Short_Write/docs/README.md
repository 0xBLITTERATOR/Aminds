# Docs — R0110

## No new ADR

Reasoned fresh — the 109th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- The Absolute Short address-computation formula (sign-extend the
  extension word directly) is reused entirely unchanged from R0109's
  own finding.
- The extension-word-first read-modify-write ordering is reused
  entirely unchanged from R0100's own finding.

This Release's only genuinely new element is the DATA-FLOW-LEVEL
COMPOSITION of the read-modify-write shape with the no-base-register
address computation — a combination of two already-proven mechanisms,
not a new subsystem relationship or dispatch shape. The MASK-shape
re-derivation (identical to R0109's own, not MOVE's own two-field
write-direction shape) was re-verified fresh via direct bit
construction, exactly as ADD's own R0075/R0076 pair already
established for a sibling mnemonic.
