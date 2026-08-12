# R0048 — Release-Specific Documentation

R0048 introduces **no new ADR** — the 43rd consecutive Release
reaching this determination (after R0006 through R0047), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write8`/`write16`, both already existing
   since R0028.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows (byte, word), reusing R0046's own exact MASK shape (`0xFFF8`)
   with only the size field substituted.

## The milestone this Release completes

With R0048, Absolute Short addressing (`(xxx).W`) is FULLY COMPLETE:
all three MOVE sizes, both directions. This is the SIXTH addressing-
mode mechanism to reach a fully-complete read/write x byte/word/long
matrix (after plain indirect, postincrement, predecrement,
displacement, indexed) - and the first whose own matrix required zero
register reads across all six of its own cells, a direct consequence
of Absolute Short having no base or index register operand at all.

## The methodological point worth stating explicitly

This Release re-confirms, rather than assumes, that this specific
direction/width combination introduces no new machinery - the same
discipline applied at R0039, R0043, and R0047, now applied a fourth
time to close out this mechanism. `am_memory_write8` already exists,
and there is no A7 exception because there is no register at all -
checked fresh, not inherited from R0040's/R0044's own conclusions for
different mechanisms.

## Fourth distinct non-collision sibling set for one mechanism

Across its own four Releases, Absolute Short has now required FOUR
DIFFERENT non-collision sibling sets: R0045's `.L`-read set
(R0025/R0029/R0033/R0037/R0041), R0046's `.L`-write set
(R0026/R0030/R0034/R0038/R0042), R0047's byte/word-read set
(R0027/R0031/R0035/R0039/R0043), and this Release's own byte/word-
write set (R0028/R0032/R0036/R0040/R0044). No two of these four sets
share a single row - the most exhaustive demonstration yet that
sibling sets are per-size, per-direction, never universal, even within
one single mechanism's own complete matrix.

See `specs/move_dn_aw_semantics_bw.md` for the full instruction-
semantics treatment.
