# R0081 — Release-Specific Documentation

R0081 introduces **no new ADR** — the 80th consecutive Release
reaching this determination (after R0006 through R0080), reasoned
fresh against Manifest §7.5's actual bar.

## Why using `cpu->pc` as an arithmetic base still doesn't need a new
ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` then `am_memory_read32`, both
   already-existing primitives composed the same way R0069 already
   established for Displacement's own extension-word-plus-effective-
   address shape.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.
   Using `cpu->pc` itself as an address-computation INPUT (rather than
   a `cpu->d[]`/`cpu->a[]` entry) is instruction semantics, not a new
   CPU-Memory interaction shape — `cpu->pc` was already being read by
   every prior handler for its own extension-word fetch, just never
   before used as an ARITHMETIC BASE. This is the exact reasoning
   MOVE's own R0053 doc comment already established, reused here
   unchanged.

## Why this mechanism permanently has no write direction

Confirmed by direct inspection of the cached Musashi opcode-table
source (reusing MOVE's own R0053 finding rather than re-deriving it
from scratch, since this is a property of PC-relative addressing in
general, not of any one mnemonic): no `add ... pcdi d`-shaped
destination row exists anywhere in the table. The Motorola PRM
disallows PC-relative addressing as a destination `<ea>` for ANY
instruction — this is a real-hardware architectural constraint, not an
implementation gap. Every ADD addressing-mode mechanism completed so
far (R0059 through R0080) eventually received a write-direction mirror
Release; R0081 is the FIRST to permanently break that pattern. Future
milestone-state tracking must reflect this explicitly (no "R0082 write
mirror" will ever be planned for this specific mechanism).

## MILESTONE THIS RELEASE ESTABLISHES

R0081 opens ADD's own EIGHTH addressing-mode mechanism, PC-Relative
Displacement, at `.L` size, read direction — the ONLY direction this
mechanism will ever have.

See `specs/add_pcdi_dn_semantics.md` for the full instruction-
semantics treatment.
