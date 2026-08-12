# R0051 — Release-Specific Documentation

R0051 introduces **no new ADR** — the 46th consecutive Release
reaching this determination (after R0006 through R0050), reasoned
fresh against Manifest §7.5's actual bar.

## Why this Release needs no new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`/`read32`, all already
   existing.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows (byte, word), reusing R0049's own exact MASK shape (`0xF1FF`)
   with only the size field substituted.

## The methodological point worth stating explicitly, not glossed over

This Release re-confirms, rather than assumes, that Absolute Long's
own first byte-sized Release introduces no new machinery. R0047
(Absolute Short's own first byte-sized Release) reached "no new
mechanism" for a DIFFERENT mechanism. This Release repeats that same
fact-check for Absolute Long specifically — `am_memory_read8`/
`read16` already exist, and there is no A7 exception because there is
no register at all — and reaches the same conclusion, but by
checking, not by assuming R0047's own conclusion automatically
transfers to a second mechanism.

## Seven-sibling non-collision proof — one more than R0049's own six

This Release's own non-collision proof checks against SEVEN prior
rows (five byte/word-read siblings plus Absolute Short's own real
byte AND word read rows) — one more sibling than R0049's own
six-sibling proof, because this is the first time a mode-111
addressing form's own non-collision check must account for ANOTHER
already-real mode-111 sub-form's own byte/word rows, not just its
own `.L` row. As more mode-111 sub-forms become real, their own
non-collision sets will keep growing — a structural consequence of
sharing the mode-111 "extended" space with an increasing number of
real siblings, worth remembering for Immediate and PC-relative
addressing's own future non-collision proofs.

See `specs/move_al_dn_semantics_bw.md` for the full instruction-
semantics treatment.
