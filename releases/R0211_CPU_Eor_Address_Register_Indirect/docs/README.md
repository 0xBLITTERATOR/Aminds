# Docs — R0211

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read32`/`write32` primitives, reused unchanged from
  AND's/OR's own equivalent WRITE-direction finding.
- EOR's own defining reversed-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0017's own Dn,Dn finding.
- The read-modify-write-at-`<ea>` shape is a data-flow-level reuse of
  AND's/OR's own already-proven WRITE-direction mechanism (R0145/
  R0178), not a new subsystem relationship or dispatch shape — EOR's
  own `<ea>` form simply has no counterpart READ direction to also
  implement.
- The "A7 applicable at the destination role, not applicable to the
  auto-modify side effect" finding is reused unchanged from every
  prior mnemonic's own Address Register Indirect Release.

**Genuinely new structural finding, documented here rather than
assumed:** EOR is the first mnemonic in this project whose `Dn,Dn` and
`<ea>` forms share the SAME opmode value, distinguished only by the
mode field — every other mnemonic used a different opmode for each.
This was independently re-confirmed via direct inspection of the
cached Musashi source before any code was written, not assumed to
follow the established pattern merely because five prior mnemonics
did.

This Release opens EOR's own `<ea>` phase — the final mnemonic in the
CMP/AND/OR/EOR family to reach that state.
