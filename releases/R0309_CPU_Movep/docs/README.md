# R0309 — Release-Specific Documentation

R0309 introduces **no new ADR**. Four more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) and
`read_address_register`'s own already-proven `(d16,An)` computation
unchanged.

## MOVEP and MOVEM: a naming trap avoided

MOVEP and MOVEM share a common prefix and superficially similar
"move multiple things" framing, but are architecturally unrelated:
MOVEM transfers a variable-sized SET of registers selected by a
bitmask, contiguous in Memory; MOVEP transfers a FIXED number of
bytes (2 or 4, by size) belonging to ONE register, deliberately
NON-contiguous in Memory (every other byte, matching the historical
8-bit peripheral bus convention). This Release's own doc comment
states the distinction explicitly up front, rather than letting a
future reader assume shared machinery from the shared name prefix.

## The first standalone byte-granular Memory write in this codebase

Every prior byte-sized write in this codebase's own history happened
as part of a wider partial-width register update - never a Memory
write of a single byte in isolation. MOVEP's own write-direction
handlers are the first genuine exception, and this Release corrects
`am_memory_write8`'s own doc comment (which had accurately claimed,
since R0027, that no CPU handler called it) to name MOVEP as its
first real caller - keeping the codebase's own documentation
synchronized with a claim that would otherwise have quietly gone
stale.

## Closing the milestone's own oldest open name

MOVEP has appeared in this codebase's own milestone tracking as a
named "not yet started" mnemonic since early in the CPU Architecture
milestone - one of the last two items (alongside MOVEM) carried that
status for many releases running. With this Release, every named
mnemonic in that tracking is now at least minimally addressed; the
milestone's own remaining scope is exception architecture (Address
Error) and timing-blocked work (interrupts/autovectoring) only.

See `specs/movep_semantics.md` for the full byte-interleaved-transfer
derivation.
