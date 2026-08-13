# R0052 — Release-Specific Documentation

R0052 introduces **no new ADR** — the 47th consecutive Release
reaching this determination (after R0006 through R0051), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write8`/`write16`, both already existing
   since R0028.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows (byte, word), reusing R0050's own exact MASK shape (`0xFFF8`)
   with only the size field substituted.

## The milestone this Release completes

With R0052, Absolute Long addressing (`(xxx).L`) is FULLY COMPLETE:
all three MOVE sizes, both directions. This is the SEVENTH addressing-
mode mechanism to reach a fully-complete read/write x byte/word/long
matrix (after plain indirect, postincrement, predecrement,
displacement, indexed, absolute short) — and the SECOND (after
Absolute Short) whose own matrix required zero register reads across
all six of its own cells.

## The methodological point worth stating explicitly

This Release re-confirms, rather than assumes, that this specific
direction/width combination introduces no new machinery — the same
discipline applied at R0039/R0043/R0047/R0051, now applied a fifth
time to close out Absolute Long. `am_memory_write8`/`write16` already
exist, and there is no A7 exception because there is no register at
all — checked fresh, not inherited from R0048's own conclusion for a
different mechanism.

## Seven-sibling non-collision proof, now confirmed on both directions

R0051 completed the first seven-sibling proof on the read side; this
Release completes the analogous proof on the write side. Combined with
R0049/R0050's own six-sibling proofs (`.L` size, both directions),
Absolute Long's own complete matrix has now demonstrated the
non-collision pattern at every size and direction combination it
offers.

See `specs/move_dn_al_semantics_bw.md` for the full instruction-
semantics treatment.
