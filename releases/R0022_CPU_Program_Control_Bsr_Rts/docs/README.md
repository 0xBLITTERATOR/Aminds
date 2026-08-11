# R0022 — Release-Specific Documentation

R0022 introduces **no new ADR** — the 17th consecutive Release
reaching this determination (after R0006 through R0021), reasoned
fresh against Manifest §7.5's actual bar. This Release deserves
careful re-derivation given it introduces the project's first
handler-initiated Memory *write* and its first new public accessor
functions since R0004.

## The first handler-initiated Memory write does not need a new ADR

ADR-0005 ("CPU-to-Memory Interaction — Direct Call, Not a Machine
Bus") was written around R0003's own scope, where the CPU only ever
*read* Memory. Its underlying rationale, though, was never about
read vs. write - it was about **arbitration**: a Machine Bus exists to
mediate *contended* access between multiple actors, and there was
(and still is) only one actor, the CPU. `am_memory_write32`'s own doc
comment, written in that same R0003, already named this exact moment
by anticipating "later real store instructions" as a legitimate future
caller. BSR being that store instruction does not introduce a second
actor, does not require arbitration, and therefore does not cross
ADR-0005's own boundary - it exercises a path the ADR's author already
scoped for, just not yet used.

## `am_cpu_get_a7`/`am_cpu_set_a7` do not need a new ADR either

These resolve a fact about the *public* `am_cpu_t` register-file model
(A7 is an alias for `usp` or `ssp`) that has been true since the
struct itself was defined - the accessors don't change what state
exists or who owns it (Manifest Sec 15.6: `usp`/`ssp` remain CPU's own
fields, unchanged), they only add a convenience function that resolves
an aliasing rule already implicit in the struct's own documentation.
R0004's own comment explicitly deferred exactly this addition until "the
Release that decodes instructions and genuinely needs them" - this
Release is that Release, and adding them now is not a new
architectural decision, it's executing on one already made.

## The five-part correction, three files, spanning eighteen Releases

See `specs/bsr_rts_semantics.md` for the full account of why
`test_cpu_bra.c`'s and `test_cpu_bcc.c`'s own `0x6100` corrections
follow the now-familiar pattern exactly (same names, same constants,
new assertions proving the real effect), while
`test_cpu_instruction_cycle.c`'s own correction is a genuinely
different sub-case: that file's test was never actually asserting a
fact ABOUT RTS - RTS was only ever a convenient stand-in for "some
real, unimplemented opcode." Recognizing that distinction precisely
(rather than mechanically applying the same "assert the new real
effect" fix everywhere) is itself the discipline worth naming: not
every correction in this category looks identical, and treating them
as if they did would have produced a worse fix (asserting something
false about what the test was originally checking).
