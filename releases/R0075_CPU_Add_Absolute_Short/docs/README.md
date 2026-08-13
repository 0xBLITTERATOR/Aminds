# R0075 — Release-Specific Documentation

R0075 introduces **no new ADR** — the 74th consecutive Release
reaching this determination (after R0006 through R0074), reasoned
fresh against Manifest §7.5's actual bar.

## Why a genuinely new MASK-derivation shape still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` then `am_memory_read32`, both
   already existing since R0004/R0008. A handler calling two Memory
   primitives in sequence is not a new interaction shape; MOVE's own
   R0045 already established this exact composition, with no base
   register at all.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been. A
   mode whose own low 3 bits happen to be a fixed sub-mode selector
   rather than a wildcarded register is still exactly one
   `{mask, match, handler}` entry, decoded identically to every other
   row — the dispatch mechanism itself does not distinguish "why" a
   bit is fixed.

`read_address_register` is NOT called at all in this handler — the
first ADD addressing-mode handler with zero register reads for its
own address computation. This is a data-flow-level fact (fewer
primitives composed, not a new one), not a new subsystem relationship.

## MILESTONE THIS RELEASE ESTABLISHES

R0075 opens ADD's own SIXTH addressing-mode mechanism, Absolute Short,
at `.L` size, read direction only — mirroring MOVE's own R0045
establishment pattern, and the FIRST ADD mechanism living in MC68000
addressing mode 111. This confirms, by direct construction and cross-
check against MOVE's own R0045 finding, that mode 111's own
MASK-derivation rule (`0xF1FF`, fixed sub-mode selector in the
register field) is genuinely different from the `mode_value * 8`-based
`0xF1F8` rule that governed every one of ADD's own first five
mechanisms (modes 010 through 110).

See `specs/add_aw_dn_semantics.md` for the full instruction-semantics
treatment.
