# R0044 — Release-Specific Documentation

R0044 introduces **no new ADR** — the 39th consecutive Release
reaching this determination (after R0006 through R0043), reasoned
fresh against Manifest §7.5's actual bar.

## Why closing the Indexed matrix still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write8`/`write16`, both already existing.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

## A mechanism now proven to full completion five times over

With this Release, Indexed addressing joins plain indirect,
postincrement, predecrement, and Displacement as a FULLY COMPLETE
addressing-mode mechanism — read and write, byte/word/long, all
twelve cells filled. This is the fifth time this project has carried
an addressing-mode mechanism through to full completion, and the
fourth time (after plain indirect, postincrement, predecrement) that
"no new mechanism" was confirmed at every one of the four Releases
needed to complete it (Indexed's own first Release, R0041, remains the
exception — the mechanism's own establishing Release, which
necessarily introduced genuinely new machinery).

## "No new mechanism," confirmed independently at each of R0044's own
two predecessors

Rather than treating "byte/word write wave needs nothing new" as a
single fact proven once and reused, this project has now independently
confirmed it FOUR separate times, once per mechanism (R0028 plain
indirect, R0032 postincrement, R0036 predecrement, R0040 Displacement)
— and this Release makes it five, checked against Indexed addressing's
own specific facts each time, never assumed by analogy alone.

See `specs/move_dn_ix_semantics_bw.md` for the full instruction-
semantics treatment, including the completed matrix table.
