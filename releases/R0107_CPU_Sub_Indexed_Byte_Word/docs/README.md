# Docs — R0107

## No new ADR

Reasoned fresh — the 106th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- The Indexed address-computation machinery (brief extension-word
  fetch plus three-term sum) is reused entirely unchanged from R0105's
  own finding.
- The narrow-read shape (genuine 8-bit/16-bit reads, not a wider
  access masked down) is reused entirely unchanged from R0089's own
  finding.
- The "`read_address_register` reused twice, for two different roles"
  finding is likewise reused unchanged from R0105's own finding.

This Release's only genuinely new element is the DATA-FLOW-LEVEL
COMPOSITION of the narrow-read shape with the brief-extension-word
addressing — a combination of two already-proven mechanisms, not a
new subsystem relationship or dispatch shape. No genuinely new
architectural pattern is introduced.

## Note on release granularity vs. ADD's own precedent

ADD's own R0074 bundled Indexed's byte/word wave for BOTH directions
(read and write) into a single Release. SUB's own established
convention — consistently applied at every one of the six prior
mechanisms (R0087-R0102) — instead splits every byte/word wave into a
separate read-direction Release and write-direction Release, matching
the granularity SUB has already used for the `.L`-size read/write
split at every mechanism. This Release follows SUB's own precedent,
not ADD's bundling shortcut, keeping the "exactly one new concept per
Release" discipline (Roadmap Sec 10) consistent within SUB's own
history rather than switching conventions mid-mnemonic.
