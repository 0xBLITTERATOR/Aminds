# R0040 — Release-Specific Documentation

R0040 introduces **no new ADR** — the 35th consecutive Release
reaching this determination (after R0006 through R0039), reasoned
fresh against Manifest §7.5's actual bar.

## Why closing the Displacement matrix still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write8`/`write16`, both already existing.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

## The "no new machinery" question, checked fresh for the write side

R0039 established that Displacement's own byte-sized READ wave needs
nothing new. This Release explicitly re-checked the same question for
the WRITE direction, rather than treating R0039's own conclusion as
automatically transferable: does `am_memory_write8` need to be
introduced? No — it exists since R0028. Does an A7 exception apply on
write-back for Displacement addressing? No — confirmed across
R0037/R0038/R0039 that An is never written back for ANY Displacement
Release, at ANY width, in EITHER direction. The answer matches R0039's
own, but was reached by checking the write-specific facts, honoring
the "reason the facts, don't assume from precedent shape" discipline
R0039 itself established.

## Matrix completion: the fourth mechanism, the same "no new mechanism"
finding a sixth time

R0026, R0030, R0034, and R0038 each confirmed "no new mechanism" for
their own mechanism's write-direction Release. R0028, R0032, and R0036
each confirmed it for their own mechanism's completing byte/word wave.
R0040 sits at the intersection of both patterns (a write-direction
byte/word wave) and confirms it a sixth time — completing Displacement
addressing's own full read/write × byte/word/long matrix, the fourth
addressing-mode mechanism in this project to reach that state.

See `specs/move_dn_di_semantics_bw.md` for the full instruction-
semantics treatment, including the completed matrix table.
