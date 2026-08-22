# R0291 — Release-Specific Documentation

R0291 introduces **no new ADR**. Twenty-four more `k_opcode_table`
rows, closing out the entire `0100 0dd0` single-operand family
(CLR/NEG/NOT/NEGX, all now 100% complete), plus one new file-local
flag helper (`set_negx_nz_flags`).

## Why NEGX needed its own dedicated Release, not a NEG bundle

R0290's own Gate 0 deliberately deferred NEGX rather than batching it
alongside NEG, even though both share the exact same opcode-row shape
and memory-form template. The reason: NEGX consumes the incoming X
flag as a genuine COMPUTATIONAL INPUT (`result = 0 - operand - X`),
not merely as an output it happens to also set — the first instruction
in this codebase to do so. Bundling it under cover of NEG's own
otherwise purely mechanical batching Release would have buried a
genuinely new mechanism inside what was, for NEG itself, a pattern
reuse exercise. This Release gives that mechanism - and its own
sticky-Z consequence - the dedicated Gate 0 treatment it deserves.

## The sticky-Z flag: the first of its kind in this codebase

Every prior flag-setting instruction in this project uses
`set_nz_flags`, which unconditionally overwrites both N and Z from
the current result. NEGX's own Z is different: "Cleared if the result
is nonzero; unchanged otherwise." This is not a minor variant - it is
a fundamentally different contract (a flag that can be left alone
depending on the computed value), so a dedicated `set_negx_nz_flags`
helper was introduced rather than trying to force `set_nz_flags` to
serve two incompatible contracts. This mirrors the precedent BTST's
own R0243 Z redefinition ("Z: Set if the bit tested is zero") already
established: when a family's own CCR definition genuinely diverges,
a dedicated helper is the honest solution, not an awkward special
case bolted onto the shared one.

The test file's own two-instruction chain test
(`test_negx_l_two_word_chain_demonstrates_sticky_z_purpose`) exists
specifically to prove this rule is not decorative: without it, a
multi-word extended-precision negation routine could not correctly
detect "the entire multi-word result was zero," since any individual
zero word partway through the chain would otherwise silently erase an
earlier word's own genuine nonzero finding.

## A property proven, not assumed: no overflow when X=1

Before writing a single test for the overflow flag, the "can NEGX ever
overflow when X=1 on entry" question was worked out algebraically (see
`specs/negx_semantics.md`) rather than left to a test to discover by
accident: for any width, negating a negative-signed operand with the
extra `-1` from an incoming X always lands the result back in
non-negative range, so overflow is structurally impossible in that
case. The test file encodes this as an explicit, positively-asserted
property (`V is genuinely NEVER set when X=1`), not merely as the
absence of a counter-example.

See `specs/negx_semantics.md` for the full instruction-semantics
treatment.
