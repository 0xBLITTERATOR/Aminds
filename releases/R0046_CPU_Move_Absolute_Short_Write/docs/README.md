# R0046 — Release-Specific Documentation

R0046 introduces **no new ADR** — the 41st consecutive Release
reaching this determination (after R0006 through R0045), reasoned
fresh against Manifest §7.5's actual bar despite introducing yet
another new MASK shape.

## Why a third MASK shape still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`write32`, both already existing.
   Two Memory operations (extension word read, then effective-address
   write), exactly as R0038's own write direction already established.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   MASK/MATCH row, one handler, decoded the same linear-scan way every
   prior row has been. ADR-0007 governs opcode-to-handler SELECTION
   mechanics, not any particular MASK's own bit shape. A mask that
   fixes 13 bits and wildcards only 3 is exactly as compatible with
   linear-scan dispatch as one that fixes 13 and wildcards a different
   3, or one that wildcards 6 - nothing about the SELECTION mechanism
   changes with the shape of any individual row's own mask.

## What IS genuinely new, named explicitly rather than glossed over

This Release's own `0xFFF8` MASK is the inverse arrangement of R0045's
own `0xF1FF`: R0045 wildcarded a destination REGISTER field (bits
11-9) while fixing a source sub-mode selector (bits 2-0); R0046 fixes
BOTH of the destination's own fields (bits 11-9 AND bits 8-6) while
wildcarding a source REGISTER field (bits 2-0) instead. This is
documented in full in `specs/move_dn_aw_semantics.md` as a distinct,
third MASK shape in this project's own Precedent Library - not treated
as "the same kind of thing as R0045" without checking, and not treated
as needing new architecture either, once actually checked.

R0046 is also the first WRITE-direction handler in the project with
zero register reads for its own address computation on either side of
the instruction - a direct consequence of Absolute Short having no
register operand at all, reused unchanged from R0045's own finding.

## "First vs mirror" pattern, confirmed a seventh time

R0026/R0030/R0034/R0038/R0042/R0044 (each mechanism's own write-
direction mirror) each needed no new machinery beyond opmode/field
substitution - direction alone has never independently required new
machinery in this project. R0046 confirms this a seventh time: the
address-computation logic is byte-for-byte identical to R0045's own,
only the write-path discipline (R0026's own handler-initiated-write
shape) and the opcode's own field roles differ.

See `specs/move_dn_aw_semantics.md` for the full instruction-semantics
treatment, including the new MASK shape's own dual-source ground-truth
verification.
