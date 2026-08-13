# R0080 — Release-Specific Documentation

R0080 introduces **no new ADR** — the 79th consecutive Release
reaching this determination (after R0006 through R0079), reasoned
fresh against Manifest §7.5's actual bar.

## Resolving the open question first: is this even a distinct mechanism?

`CPU_MILESTONE_STATE.md` flagged, at R0079's own freeze, an open
question for this Release's own Gate 0: does Absolute Long have a
meaningfully distinct byte/word wave, given its own addressing FIELD
is always 32-bit regardless of operand size (unlike Absolute Short's
own 16-bit field)? Direct inspection of the cached Musashi
opcode-table source resolved this before any code was written: the
general `add 8/16 er .` / `add 8/16 re .` catch-all rows' own
allowed-ea legend lists `L` (absolute long) as a legal source/
destination class independently of `W` (absolute short), at both byte
and word operand sizes. Real MC68000 hardware genuinely supports
`ADD.B (xxx).L,Dn` as a distinct opcode from `ADD.B (xxx).W,Dn` — the
operand width and the address-field width are orthogonal choices, both
independently encoded. This Release therefore proceeds as a real,
necessary addition, not a skipped "redundant" wave.

## Why the byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32` (for the address) then
   `am_memory_read8`/`read16`/`write8`/`write16` (for the narrow
   operand), all already-existing primitives composed the same way
   R0077 already established for Absolute Short's own byte/word wave.

2. **The opcode dispatch table (ADR-0007).** Unaffected — four more
   rows, decoded the same linear-scan way every prior row has been.

No new helper is introduced. The four handlers narrow the operand
width of the already-proven `.L` Absolute Long shape (R0078's own read
direction, R0079's own write direction) while keeping the ADDRESS
computation itself unchanged (still a single 32-bit `am_memory_read32`
call) — a data-flow-level narrowing, not a new subsystem relationship.

## MILESTONE THIS RELEASE ESTABLISHES

R0080 closes ADD's own Absolute Long mechanism completely — all three
sizes, both directions — the SEVENTH ADD addressing-mode mechanism to
reach that state at every size it supports (after plain Address
Register Indirect, Postincrement, Predecrement, Displacement, Indexed,
Absolute Short).

See `specs/add_al_dn_semantics_bw.md` for the full instruction-
semantics treatment.
