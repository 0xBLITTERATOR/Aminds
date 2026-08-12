# R0050 — Release-Specific Documentation

R0050 introduces **no new ADR** — the 45th consecutive Release
reaching this determination (after R0006 through R0049), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`/`write32`, both already existing.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, reusing R0046's own exact `0xFFF8` MASK shape with only the
   sub-mode field changed.

## "First vs mirror" pattern, confirmed an eighth time

R0026/R0030/R0034/R0038/R0042/R0046 (each mechanism's own write-
direction mirror) each needed no new machinery beyond opmode/field
substitution — direction alone has never independently required new
machinery in this project. R0050 confirms this an eighth time: the
address-computation logic is byte-for-byte identical to R0049's own,
only the write-path discipline and the opcode's own field roles
differ.

## Six-sibling non-collision proof, now confirmed on both directions

R0049 completed the project's first six-sibling non-collision proof on
the read side. This Release completes the analogous proof on the
write side — confirming the six-sibling pattern (five `.L` siblings
plus Absolute Short's own real row) generalizes to both directions of
Absolute Long addressing, not just the read direction.

See `specs/move_dn_al_semantics.md` for the full instruction-semantics
treatment.
