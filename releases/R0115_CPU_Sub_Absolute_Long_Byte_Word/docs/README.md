# Docs — R0115

## No new ADR

Reasoned fresh — the 114th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The Absolute Long address-computation formula (single 32-bit read,
  no sign-extension) is reused entirely unchanged from R0113's own
  finding.
- The narrow-read shape (genuine 8-bit/16-bit reads, not a wider
  access masked down) is reused entirely unchanged from R0089's own
  finding.

This Release's only genuinely new element is the DATA-FLOW-LEVEL
COMPOSITION of the narrow-read shape with the no-base-register,
no-sign-extension address computation — a combination of two
already-proven mechanisms, not a new subsystem relationship or
dispatch shape. The MATCH derivation (opmode-weight subtraction from
R0113's own `.L` MATCH) was cross-checked against R0114's own write-
direction MATCH, confirming the arithmetic is a property of the
MC68000's own opcode encoding, not something specific to Absolute
Long.
