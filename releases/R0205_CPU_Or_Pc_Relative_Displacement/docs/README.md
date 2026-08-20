# Docs — R0205

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this Release
  adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives, reused unchanged from AND's
  own R0172 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0177's own finding.
- The PC-relative base formula (`pc+2`, the extension word's own
  address) is reused unchanged from MOVE's own R0053/ADD's own
  R0081/AND's own R0172 finding — a property of PC-relative addressing
  in general, not specific to any one mnemonic.
- The "no write direction, by real hardware construction" finding is
  re-verified fresh (not assumed) via direct inspection of AND's own
  R0172 finding and Musashi's own opcode table, and is documented here
  as a first-class fact: this is the FIRST OR addressing-mode
  mechanism to permanently break the "every mechanism eventually gets a
  write-direction mirror Release" pattern established across
  R0177-R0204.
- The "A7 not applicable" finding continues, for a THIRD distinct
  reason within OR's own history (after "no auto-modify" for
  Displacement/Indexed and "no register operand whatsoever" for
  Absolute Short/Long): here, there is no An/Dn register operand of any
  kind at all — the base is the program counter itself.

No genuinely new architectural pattern is introduced. This Release
opens OR's own eighth addressing-mode mechanism, PC-relative
Displacement, established permanently as a read-only mechanism.
