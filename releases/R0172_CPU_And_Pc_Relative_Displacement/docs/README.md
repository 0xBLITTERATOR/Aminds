# Docs — R0172

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this Release
  adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives, reused unchanged from ADD's
  own R0081 finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding.
- The PC-relative base formula (`pc+2`, the extension word's own
  address) is reused unchanged from MOVE's own R0053/ADD's own R0081
  finding — a property of PC-relative addressing in general, not
  specific to any one mnemonic.
- The "no write direction, by real hardware construction" finding is
  re-verified fresh (not assumed) via direct inspection of ADD's own
  R0081 finding and Musashi's own opcode table, and is documented here
  as a first-class fact: this is the FIRST AND addressing-mode
  mechanism to permanently break the "every mechanism eventually gets a
  write-direction mirror Release" pattern established across
  R0144-R0171.
- The "A7 not applicable" finding continues, for a THIRD distinct
  reason within AND's own history (after "no auto-modify" for
  Displacement/Indexed and "no register operand whatsoever" for
  Absolute Short/Long): here, there is no An/Dn register operand of any
  kind at all — the base is the program counter itself.

No genuinely new architectural pattern is introduced. This Release
opens AND's own eighth addressing-mode mechanism, PC-relative
Displacement, established permanently as a read-only mechanism. This is
the twenty-ninth consecutive Release in AND's own fresh sub-streak
(49th overall since R0123's own ADR-0008) to reach this conclusion.
