# R0027 — Release-Specific Documentation

R0027 introduces **no new ADR** — the 22nd consecutive Release
reaching this determination (after R0006 through R0026), reasoned
fresh against Manifest §7.5's actual bar. This Release adds the
project's first new public Memory primitive since R0004
(`am_memory_read8`/`write8`), which deserves careful re-derivation
rather than being waved through by habit, precisely because touching
`am_memory.h`/`.c`'s own public interface is rare (unchanged since
R0004's own `read16`/`write16` addition, 23 Releases ago).

## Why a new Memory primitive still doesn't need a new ADR

The candidate architectural boundary this Release could plausibly
cross, examined explicitly:

**CPU-to-Memory interaction (ADR-0005).** `am_memory_read8`/`write8`
are new FUNCTIONS, not a new RELATIONSHIP - CPU still calls Memory's
own public accessors directly, still the only actor, still no
arbitration need. The new functions mirror `am_memory_read16`/
`write16`'s own already-established shape (same bounds-check style,
same signature convention) exactly, narrowed to a single byte. Adding
a new access GRANULARITY to an existing, already-ADR-approved
caller/callee relationship is not itself a new architectural decision
- R0004's own `read16`/`write16` addition (alongside R0003's own
`read32`/`write32`) already established that Memory's own public
interface grows incrementally as concrete instruction-level needs
arise, without each new width requiring its own ADR.

The dispatch mechanism (ADR-0007) is likewise untouched: two more
table rows, decoded the same way every prior row has been -
`handle_move_b_ai_dn` and `handle_move_w_ai_dn` each own their own
opcode's full decode, including the source register field's own A7
special case (via `read_address_register`, reused unchanged from
R0025), without introducing any shared/branching dispatch logic.

## A research-process finding worth recording precisely

During Gate 0, deriving this Release's own ground-truth citation
against the Musashi 68000 core's own opcode-table generator required
resolving a genuine ambiguity in how Musashi names its own table rows
- see `specs/move_ai_dn_semantics_bw.md` for the full account. The
short version: a row's own label text ("ai d", "d a", "d .") does not
by itself reveal which operand is source and which is destination:
this had to be resolved by decoding the row's actual bit pattern and
cross-checking the resulting MATCH value against this project's own
already-frozen, independently-verified R0025/R0026 encodings.
This is not a functional defect in any frozen Release - R0025's own
`MOVE.L (An),Dn` encoding was, and remains, correct, verified through
other independent means at the time. It is a citation-precision
lesson: don't cite a ground-truth table row by its label alone: decode
the bit pattern and cross-check the resulting value against an
independently-known-correct anchor first, the same "verify, don't
just read the summary" discipline this project has applied to
WebSearch/WebFetch results throughout, now extended to a table's own
row NAMES.

## `read_address_register`'s own reuse, confirmed a third time

R0026 already confirmed `read_address_register` (R0025) required zero
modification for reuse on the destination side. This Release confirms
it again, twice more (byte and word sizes, both on the source side
where R0025 first used it) - the helper's own generality (it simply
takes a plain register index, with no assumption about opcode field
position or instruction size) continues to hold exactly as designed.

See `specs/move_ai_dn_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding derivation, the two
adjacency non-hazards (MOVEA, An-direct source), and the two-sided
partial-width write idiom this Release combines with R0025's own
Memory-fetch mechanism for the first time.
