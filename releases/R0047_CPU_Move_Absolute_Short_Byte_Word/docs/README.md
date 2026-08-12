# R0047 — Release-Specific Documentation

R0047 introduces **no new ADR** — the 42nd consecutive Release
reaching this determination (after R0006 through R0046), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`, both already existing
   since R0027.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows (byte, word), reusing R0045's own exact MASK shape (`0xF1FF`)
   with only the size field substituted, the standard top-nibble
   substitution kind already used five times before (R0027, R0031,
   R0035, R0039, R0043).

## The methodological point worth stating explicitly, not glossed over

This Release re-confirms, rather than assumes, that Absolute Short's
own first byte-sized Release introduces no new machinery. R0027 (plain
indirect's own first byte-sized Release) introduced
`am_memory_read8`. R0031 (postincrement's own first byte-sized
Release) introduced the real A7 byte-size exception. R0039 and R0043
(displacement's and indexed's own first byte-sized Releases) each
independently checked the facts and found NEITHER prior need was
present for THEIR OWN mechanism, reaching "no new mechanism." This
Release repeats that same fact-check for Absolute Short specifically -
`am_memory_read8` already exists, and there is no A7 exception because
there is no register at all - and reaches the same conclusion, but by
checking, not by assuming R0039's/R0043's own conclusions
automatically transfer to a third mechanism.

## Non-collision sibling set, explicitly distinguished from R0045's own

This Release's own five-sibling non-collision proof checks a
DIFFERENT set of rows (R0027/R0031/R0035/R0039/R0043, the byte/word-
READ siblings) than R0045's own `.L`-read five-sibling proof
(R0025/R0029/R0033/R0037/R0041) - sibling sets are per-size, never
universal across a mechanism's own whole matrix, a lesson first named
explicitly at R0043's own freeze and reapplied here for the sixth
mechanism.

See `specs/move_aw_dn_semantics_bw.md` for the full instruction-
semantics treatment.
