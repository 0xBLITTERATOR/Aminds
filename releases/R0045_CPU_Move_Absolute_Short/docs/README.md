# R0045 — Release-Specific Documentation

R0045 introduces **no new ADR** — the 40th consecutive Release
reaching this determination (after R0006 through R0044), reasoned
fresh against Manifest §7.5's actual bar despite introducing a
genuinely new MASK shape.

## Why a new MASK shape still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`read32`, both already existing.
   Two Memory accesses (extension word, then effective address),
   exactly as R0037's own read direction already established.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   MASK/MATCH row, one handler, decoded the same linear-scan way every
   prior row has been. ADR-0007 governs opcode-to-handler SELECTION
   mechanics — a table of `{mask, match, handler}` triples, scanned
   linearly — not any particular MASK's own bit shape. A mask with
   fixed low bits is exactly as compatible with linear-scan dispatch
   as a mask with wildcarded low bits; nothing about the SELECTION
   mechanism changes.

## What IS genuinely new, named explicitly rather than glossed over

Absolute Short is the first addressing mode where the opcode's own low
3 bits are a FIXED sub-mode selector rather than a wildcarded register
field — this changes the MASK's own numeric value (`0xF1FF` instead of
the `0xF1F8` shape used by every prior mode-010-through-110 row), but
not the dispatch MECHANISM itself. This distinction — a new instance
of an existing mechanism's own parameter space, versus a new mechanism
— is exactly what ADR-0007 exists to arbitrate, and it was reasoned
through explicitly here rather than assumed.

Absolute Short is also the first addressing mode with NO register
operand contributing to its own address computation — the extension
word's own sign-extended value IS the address, with no base or index
register addend. This is documented in full in
`specs/move_aw_dn_semantics.md` as instruction semantics, not treated
as an architectural gap requiring new machinery.

## "First" pattern, confirmed at its simplest instance yet

R0025/R0029/R0033/R0037/R0041 (each mechanism's own FIRST instruction)
each introduced new address-computation machinery of increasing
complexity, culminating in R0041's own four-sub-field extension-word
decode. R0045, as Absolute Short's own first instruction, breaks that
trend deliberately — it is the simplest "first" release in the
project's own history, with zero register reads for its own address
computation. This was flagged as the expected shape in
`CPU_MILESTONE_STATE.md`'s own prior "Next Atomic Action" entry, and
confirmed, not merely assumed.

See `specs/move_aw_dn_semantics.md` for the full instruction-semantics
treatment, including the new MASK shape's own dual-source ground-truth
verification.
