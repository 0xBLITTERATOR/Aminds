# R0077 — Release-Specific Documentation

R0077 introduces **no new ADR** — the 76th consecutive Release
reaching this determination (after R0006 through R0076), reasoned
fresh against Manifest §7.5's actual bar.

## Why the byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`/`write8`/`write16`, all
   already existing since R0004/R0008/R0009/R0027. Narrowing an
   already-proven `.L`-size handler's Memory-access width is not a new
   interaction shape.

2. **The opcode dispatch table (ADR-0007).** Unaffected — four more
   rows, decoded the same linear-scan way every prior row has been.

No new helper is introduced. The four handlers narrow the width of the
already-proven `.L` Absolute Short shape (R0075's own read direction,
R0076's own write direction), with no register read to reconsider at
any size, in either direction — Absolute Short's own defining fact (no
register operand whatsoever) is size-independent by construction.

## A test-authoring lesson worth recording

During Gate 4, two checks failed on the first `verify` run: both
byte-sized failure tests (`_source_read_failure_...`/
`_destination_read_failure_...`) used extension-word address `0x03FF`,
copied from the `.L`-size version's own out-of-range literal. But
`0x03FF` is the LAST valid byte offset in this project's own
1024-byte interim Memory (valid indices `0..1023`) — a 1-byte read
there succeeds. The `.L`-size version needed 4 bytes of headroom past
`0x03FF` to genuinely go out of range; a byte-size read needs none.
Fixed by using `0x0400` (1024, genuinely one past the end) for both
byte-sized tests. The lesson, worth re-applying at every future
byte/word wave: an out-of-range address literal chosen for a WIDER
size does not automatically stay out-of-range when the access is
NARROWED — the boundary arithmetic must be re-verified explicitly per
size, not copied from the `.L`-size version's own literal.

## MILESTONE THIS RELEASE ESTABLISHES

R0077 closes ADD's own Absolute Short mechanism completely — all three
sizes, both directions — the SIXTH ADD addressing-mode mechanism to
reach that state at every size it supports (after plain Address
Register Indirect, Postincrement, Predecrement, Displacement,
Indexed).

See `specs/add_aw_dn_semantics_bw.md` for the full instruction-
semantics treatment.
