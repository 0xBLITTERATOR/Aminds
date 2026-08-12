# R0042 — Release-Specific Documentation

R0042 introduces **no new ADR** — the 37th consecutive Release
reaching this determination (after R0006 through R0041), reasoned
fresh against Manifest §7.5's actual bar.

## Why the write direction still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write32`, already existing.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded
   the same way every prior row has been.

## Direction vs. mechanism: the distinction this Release makes explicit

R0041 was Indexed addressing's own FIRST instruction and needed
genuinely new machinery because it established the MECHANISM. R0042 is
that mechanism's own write-direction mirror and needs none, because
the mechanism itself — extension-word sub-field decoding, the
three-term address sum, A7-as-index aliasing — was already fully
solved by R0041 and is reused verbatim. This Release names that
distinction explicitly rather than leaving readers to infer it: "new
machinery" tracks the MECHANISM, not the DIRECTION, and every prior
addressing mode in this project (plain indirect, postincrement,
predecrement, displacement) already demonstrated this same pattern
before Indexed addressing arrived.

## "First vs. mirror," confirmed a sixth time

R0026, R0030, R0034, R0038, and R0040 each confirmed "no new
mechanism" for their own mechanism's write-direction Release. R0042
confirms it a sixth time, for Indexed addressing specifically -
`handle_move_l_dn_ix` is a pure combination of R0026's own write-path
discipline and R0041's own extension-word/three-term-sum computation.

See `specs/move_dn_ix_semantics.md` for the full instruction-semantics
treatment, including both independent encoding derivations (already
performed during R0041's own Gate 0, re-verified here).
