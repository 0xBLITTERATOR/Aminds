# R0038 — Release-Specific Documentation

R0038 introduces **no new ADR** — the 33rd consecutive Release
reaching this determination (after R0006 through R0037), reasoned
fresh against Manifest §7.5's actual bar.

## Why the write direction still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write32`, already existing, exactly as
   R0026/R0030/R0034 already do for their own write directions.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been.

Neither boundary moves. This mirrors R0037's own reasoning exactly,
just for the write side instead of the read side of the same
mechanism.

## "First vs. mirror," confirmed a fifth time

R0026/R0030/R0034 each confirmed that the Release completing an
addressing mode's own write direction typically needs no new
mechanism, once the mode's own first (read-direction) Release has
already proven the machinery. R0038 confirms this a fifth time:
`handle_move_l_dn_di` is a pure combination of R0026's own write-path
discipline and R0037's own extension-word/sign-extension mechanism,
with zero new correctness-critical machinery of its own.

## A caught arithmetic error, worth recording explicitly

During Gate 0, an initial attempt to derive this Release's own MATCH
value by re-applying R0037's own `*8`-per-step substitution (the step
size correct for the SOURCE-mode field, bits 5-3) produced `0x2098` —
which does NOT match Musashi's own raw table decode of `0x2140` for
the explicitly-named `move 32 di d` row. Re-deriving from the actual
bit layout (destination mode occupies bits 8-6, a different field with
a different place value, `2^6 = 0x40` per step) resolved the
discrepancy and reproduced `0x2140` exactly, matching the direct
Musashi decode. This is a fresh, concrete instance of R0023's own
MASK-derivation lesson ("always re-derive from the actual bit-layout
table, never pattern-match a prior instruction's own shape") — applied
here to a MATCH-value step size rather than a MASK, and caught before
any implementation code was written, during Gate 0 research itself.

See `specs/move_dn_di_semantics.md` for the full instruction-semantics
treatment, including both independent encoding derivations and the
completed `.L` matrix table for Displacement addressing.
