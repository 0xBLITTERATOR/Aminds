# R0252 — Release-Specific Documentation

R0252 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `roxl,32,r`/
`roxr,32,r` reference handlers — instruction semantics (documented in
`specs/roxl_roxr_register_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why this Release completes the register-count family, and what that milestone means

ASL/ASR (R0249), LSL/LSR (R0250), ROL/ROR (R0251), and ROXL/ROXR
(R0252, this Release) together complete every `tt` value the
register-count, `.L`-size, Dn-destination Shift/Rotate table shape
supports - mirroring the quick-count family's own R0245-R0248
completion. This is a completion of the register-count SUB-family, not
of Shift/Rotate overall: `.B`/`.W` sizes and every Memory `<ea>`
destination form remain entirely unscoped for both the quick-count and
register-count forms alike, each its own future Release.

## Why ROXL/ROXR needed its own Gate 0, not an assumption from ROL/ROR's own R0251 shape

It would have been tempting to assume ROXL/ROXR's own register-count
form is "ROL/ROR's own two-way branch, plus X" - a small patch on
R0251's own shape. Musashi's own `roxl,32,r`/`roxr,32,r` handlers show
this assumption would have been wrong in a way that matters for
testing: the 33-bit rotation's own period (33) does not divide evenly
into the `Dx & 0x3F` range the same way 32 does for ROL/ROR, and the
CONSEQUENCE for C is the OPPOSITE of ROL's/ROR's own finding - where
ROL/ROR diverge between their two zero-equivalent inputs, ROX's own
two zero-equivalent inputs are genuinely equivalent. A patched-together
implementation built on the ROL/ROR mental model would very plausibly
have gotten the periodicity right (33-bit rotations were already
established at R0248) while getting this specific divergence-vs-
equivalence distinction backwards, since "recompute C from a bit of
the operand at the full-rotation boundary" (ROL's/ROR's own shape)
is the MORE intuitive-seeming behavior to reach for by analogy, not
"C always just mirrors X, in every branch" (ROX's own actual shape).
Re-deriving fresh from Musashi's own source, rather than patching
R0251's own logic, caught this before any test was written.

## Why the equivalence test needed to be two-sided (both starting X values), like R0251's own divergence test

The `orig_shift == 0` vs. `orig_shift == 33` equivalence claim is only
meaningfully tested if it is checked across BOTH possible starting `X`
values, not just one. A single test using `X` starting SET could not
rule out an implementation that unconditionally SETS `C` regardless of
input (which would coincidentally "match" a starting-X-set test), and
a single test using `X` starting CLEAR could not rule out the
opposite. Testing both starting states, with the SAME operand and the
SAME two `orig_shift` values in each, positively demonstrates `C`
genuinely tracks X's own current value rather than any fixed constant
- while ALSO confirming the two `orig_shift` values remain equivalent
to each other within each X state.

See `specs/roxl_roxr_register_semantics.md` for the full
instruction-semantics treatment.
