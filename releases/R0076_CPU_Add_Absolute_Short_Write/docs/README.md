# R0076 — Release-Specific Documentation

R0076 introduces **no new ADR** — the 75th consecutive Release
reaching this determination (after R0006 through R0075), reasoned
fresh against Manifest §7.5's actual bar.

## Why the write-direction mirror still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` then `am_memory_read32` then
   `am_memory_write32`, all already existing since R0004/R0008/R0009.
   A handler composing three already-proven Memory primitives in
   sequence is not a new interaction shape; R0070 already established
   this exact three-operation composition for a different addressing
   mode.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

## The MASK-shape question, resolved explicitly rather than assumed

Gate 0 explicitly checked whether ADD's write-direction Absolute Short
row needs its own genuinely different MASK, the way MOVE's own write
direction did (`0xFFF8` vs. MOVE's own read-direction `0xF1FF`). The
answer is no: MOVE's own two independent addressing fields (source
AND destination, each with its own mode+register sub-fields) is a
structural property of MOVE's own opcode format, not of "write
direction" in general. ADD has only ever had ONE `<ea>` field plus one
Dn field, with a single opmode field selecting size+direction — this
was already established at R0060 (ADD's own first write-direction
mechanism) and is confirmed once again here, at the sixth mechanism,
to still hold. `AM_CPU_OPCODE_ADD_L_DN_AW_MASK = 0xF1FF`, identical to
R0075's own read-direction mask.

## MILESTONE THIS RELEASE ESTABLISHES

R0076 closes ADD's own Absolute Short mechanism completely at `.L`
size, both directions — the SIXTH ADD addressing-mode mechanism to
reach that state (after plain Address Register Indirect, Postincrement,
Predecrement, Displacement, Indexed).

See `specs/add_dn_aw_semantics.md` for the full instruction-semantics
treatment.
