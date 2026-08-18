# Docs — R0124

## No new ADR

Reasoned fresh — the first Release of a NEW consecutive-no-new-ADR
count (R0123 immediately prior required ADR-0008, breaking the old
117-release streak for a well-motivated reason):

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32` primitive, reused unchanged from MOVE's/ADD's/
  SUB's own plain Address Register Indirect finding.
- CMP's own defining "compute but never store" and "X never touched"
  shapes are unchanged from CMP.L Dn,Dn's own R0012 finding, now
  re-confirmed (not merely assumed) at this new addressing mode via
  direct inspection of Musashi's own handler source.

No genuinely new architectural pattern is introduced. The permanent
"CMP has no write direction, ever" structural fact (see Section 2 of
the Release Document) is a property of CMP's own opcode encoding,
confirmed once here and expected to hold for the rest of CMP's own
addressing-mode surface without needing re-confirmation at every future
mechanism — though each mechanism's own address-computation formula
still gets independently verified, per this project's own established
"reuse across mnemonic boundary" discipline.
