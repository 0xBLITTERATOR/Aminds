# R0031 — Release-Specific Documentation

R0031 introduces **no new ADR** — the 26th consecutive Release
reaching this determination (after R0006 through R0030), reasoned
fresh against Manifest §7.5's actual bar despite implementing a real
hardware exception that took three Releases (R0029, R0030, R0031) to
reach.

## Why implementing the A7 byte-size exception still doesn't need a
new ADR

The two candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected - the A7
   exception lives entirely in how much to increment a CPU-internal
   register by, not in any Memory access shape.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

Neither boundary moves. The A7 exception is INSTRUCTION SEMANTICS (a
detail of exactly how much postincrement adds, for one specific
register at one specific width) - not a new subsystem relationship or
a new dispatch mechanism. It is documented with real weight in
`specs/move_pi_dn_semantics_bw.md` precisely because it is a genuine,
easy-to-get-wrong hardware fact, not because it crosses an
architectural boundary.

## A three-Release arc, worth naming as a pattern

R0029 identified the A7 byte-size exception during its own Gate 0
research and explicitly deferred it (documented in its own "Deferred"
section, not silently dropped). R0030 (the write-direction mirror of
R0029, `.L`-only) re-stated the same deferral, since it also didn't
touch byte width. R0031 - the first byte-sized Release in this
addressing-mode family - is where the deferred fact was finally
implemented. This is offered as a general precedent for this
project's own future addressing-mode work: when a real hardware
exception applies only at a WIDTH or DIRECTION not yet reached by the
current Release, explicitly deferring it (Manifest Sec 7.4/8.2's own
documentation discipline) rather than silently generalizing or
guessing is the correct move - and it is fine, even expected, for the
deferral to span more than one Release before the relevant width is
finally reached.

## The narrow-scope helper design, explained

`postincrement_byte_amount` was deliberately NOT designed as a general
"postincrement amount for any size" function (which would need a
`size_in_bytes` parameter and a less obvious two-case-collapsing-to-
one-case shape for word/long). Word's own increment needs no
conditional at all - it is unconditionally 2, for every register,
including A7. Building a general function that word/long would call
into (with their own sizes as parameters) would introduce a needless
layer for a computation that, at those widths, has no actual
branching logic. This mirrors the project's own standing bias toward
"a few duplicated lines over a premature abstraction" (see the
`aminds-dev-process` memory's own recorded precedent from R0021's
`resolve_conditional_branch` decision) - `handle_move_w_pi_dn`
hardcodes its own flat `+2` rather than calling through a helper that
would, for that call site, always evaluate to the same trivial
constant.

See `specs/move_pi_dn_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding derivation and the
explicit contrast-based test design proving the exception applies to
exactly the right register at exactly the right width.
