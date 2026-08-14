# Docs — R0109

## No new ADR

Reasoned fresh — the 108th consecutive Release reaching this
conclusion:

- The dispatch mechanism itself (ADR-0007) is unchanged — a mode
  whose own low 3 bits happen to be fixed rather than wildcarded is
  still exactly one row, decoded exactly like every other row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives.
- The Absolute Short address-computation formula (sign-extend the
  extension word directly, no register read at all) is reused entirely
  unchanged from MOVE's own R0045/ADD's own R0075 finding.

No genuinely new architectural pattern is introduced. The MASK-shape
difference (`0xF1FF` vs. the usual `0xF1F8`) was re-verified fresh via
direct bit construction rather than assumed to transfer merely because
ADD's own R0075 already established it for a sibling mnemonic — this
is a property of the MC68000's own opcode encoding (mode 111's low 3
bits are a fixed sub-mode selector, not a wildcarded register field),
not something specific to ADD.
