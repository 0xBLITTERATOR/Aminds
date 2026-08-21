# R0250 — Release-Specific Documentation

R0250 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `lsl,32,r`/`lsr,32,r`
reference handlers — instruction semantics (documented in
`specs/lsl_lsr_register_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why LSL/LSR were batched together, unlike R0249's own conservative ASL/ASR-only scope

R0249 deliberately scoped itself to only ASL/ASR because the
register-count form's own three-way branch (`count == 0`, `1 <= count
< 32`, `count >= 32`) had no precedent anywhere in this codebase. That
architecture is now proven correct (60 passing checks, zero
test-authoring bugs) and this Release's own Gate 0 confirmed - by
directly reading Musashi's own `lsl,32,r`/`lsr,32,r` handlers, not by
assumption - that LSL/LSR reuse the identical branch shape with only
narrow, well-understood differences (V always clear; LSR's own
`count >= 32` behavior reading a single bit only at count == 32
exactly rather than persisting a sign). Batching both mnemonics into
one Release here follows the Optimization Protocol's own "batch
aggressively once a pattern is proven" guidance directly.

## Why this Release's own Gate 0 went further than its own scope, and what that bought

Before committing to the LSL/LSR-only scope, Musashi's own `rol,32,r`/
`ror,32,r`/`roxl,32,r`/`roxr,32,r` handlers were ALSO read during this
Release's own Gate 0 - not to implement them here, but to verify
whether the three-way branch pattern generalizes to the remaining four
register-count mnemonics too, which would have justified an even
larger batch. It does not: ROL's/ROR's own register-count form uses a
genuinely different two-way branch, with the rotation amount reduced
modulo 32 (`shift = orig_shift & 31`) rather than a distinct `count >=
32` collapse branch, and a subtle distinction between `orig_shift ==
0` (a true no-op) and `orig_shift == 32` (value unchanged, but `C`
freshly recomputed from a full-rotation formula) that has no analogue
in ASL/ASR/LSL/LSR at all. This finding is recorded here so the next
Release opening ROL/ROR's own register-count form does not need to
re-derive it from scratch, and so nobody mistakenly assumes this
Release's own two-mnemonic batch could simply have been extended to
six.

## Why LSR's own `count >= 32` divergence from ASR needed a dedicated cross-mnemonic test, not a same-family assumption

It would have been easy to assume LSR's own `count >= 32` behavior
mirrors ASR's own R0249 finding, since both mnemonics share the same
`count == 0`/`1 <= count < 32`/`count >= 32` branch STRUCTURE and both
are "the right-shift half" of their own respective pair. The two
mnemonics' own `count >= 32` FLAG behavior genuinely diverges though:
ASR's own sign persists across every count `>= 32` (since the result
itself keeps depending on the sign for every such count); LSR's own
result is unconditionally `0` for every count `>= 32`, so there is
nothing left for `C`/`X` to keep tracking past the single exact point
(`count == 32`) where the departing top bit is still meaningful. A
dedicated test using `count = 40` (not `32`) with bit 31 set was
required to positively demonstrate this divergence, since testing only
`count == 32` could not distinguish "LSR's own C/X read bit 31 always
past 32" (an incorrect, ASR-mirrored implementation) from "LSR's own
C/X read bit 31 only at exactly 32" (the correct, independently
re-derived behavior).

See `specs/lsl_lsr_register_semantics.md` for the full
instruction-semantics treatment.
