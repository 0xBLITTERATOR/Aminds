# R0057 — Release-Specific Documentation

R0057 introduces **no new ADR** — the 52nd consecutive Release
reaching this determination (after R0006 through R0056), reasoned
fresh against Manifest §7.5's actual bar despite introducing a
genuinely new handler shape.

## Why the single-fallible-operation shape still doesn't need a new
ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`, already existing since R0004.
   ADR-0005's own contract governs HOW the CPU talks to Memory
   (through these primitives, not directly touching a backing array),
   not how MANY times a given handler must call them. A handler with
   only one fallible operation is a valid, simpler instance of the
   same contract every prior handler already follows.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.
   ADR-0007 governs handler SELECTION, not a handler's own internal
   operation count.

The absence of an effective-address computation is instruction
semantics (Immediate addressing genuinely has no address to compute),
not a new subsystem relationship or dispatch shape.

## The genuinely new fact, verified via Musashi's own C decode logic

It would have been easy to assume immediate operands are fetched via
some `m68ki_get_ea_*` function, the way every prior addressing mode's
own value has been (even Absolute Long's own address-forming read
used `am_memory_read32` at an address that was itself dereferenced
afterward). This was resolved by reading Musashi's own `OPER_I_32()`
macro directly: it expands to `m68ki_read_imm_32()`, a DIRECT read
primitive with no address-computation step at all — confirming the
extension words themselves ARE the value, not something to
dereference.

## The third distinct "no write direction" reason in this project's
history

R0053's own PC-relative Displacement and R0055's own PC-relative
Indexed both established "no write direction" for the SAME underlying
reason (real MC68000 hardware forbids these modes as a destination,
even though a well-formed effective address exists). Immediate
addressing's own "no write direction" is structurally different: there
is no address at all to write to — `MOVE.L Dn,#imm` is not merely
illegal, it isn't even semantically well-formed. This distinction is
stated explicitly here rather than silently reusing the PC-relative
mechanisms' own phrasing.

## The sequencing decision, reasoned fresh: `.L` first, then a
dedicated byte/word wave

Considered bundling all three sizes given the mechanism's own overall
simplicity, but decided against it: the byte-sized immediate has its
own genuinely new fact (Musashi's own `m68ki_read_imm_8` reads a FULL
16-bit word and masks to the low byte, unlike every other byte-sized
handler's own direct 8-bit Memory read) deserving its own dedicated
Release, consistent with this project's "prove one new fact at a
time" discipline.

See `specs/move_imm_dn_semantics.md` for the full instruction-
semantics treatment, including the Musashi source citations that
resolved both the "no effective address" and "no write direction"
questions.
