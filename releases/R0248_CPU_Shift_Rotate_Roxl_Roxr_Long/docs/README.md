# R0248 — Release-Specific Documentation

R0248 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `roxl,32,s`/
`roxr,32,s` reference handlers — instruction semantics (documented in
`specs/roxl_roxr_semantics.md`), not a dispatch-mechanism or module-
boundary change.

## Why the 33-bit rotation needed its own derivation, not reuse of ROL/ROR

ROL/ROR (R0247) established that plain Rotate never touches `X` at
all. It would have been easy to assume ROXL/ROXR simply "add X back
in" on top of that same formula, but the two families are not related
by a small patch - ROXL/ROXR rotate the OLD `X` value itself through
the register as part of the same operation, which changes where every
bit in the 32-bit result comes from, not just whether `X` participates
in the CCR. The single-bit rotate-through-X step was hand-simulated
iterated `data` times to derive the closed-form formulas fresh, rather
than reasoning by analogy from ROL's/ROR's own shape.

## Why the ROXR formula needed a numeric cross-check the others didn't

ROXL's own formula was verified by a full hand hex-arithmetic trace
against an independent 64-bit-rotate method during derivation. The
symmetric hand-trace for ROXR proved error-prone to perform reliably
by hand - the bit-packing direction for a right rotation is easy to
get subtly backwards when working the arithmetic by hand. Rather than
trust an unverified hand derivation for the one formula most exposed
to that risk, a standalone 256-case numeric cross-check was run
against an iterative single-bit reference implementation before any
test file was written, catching zero mismatches and closing that gap
with the same rigor the other three Shift/Rotate types received.

## Why this Release completes the family, not the milestone

ASL/ASR (R0245), LSL/LSR (R0246), ROL/ROR (R0247), and ROXL/ROXR
(R0248, this Release) together complete every `tt` value the quick-
count, `.L`-size, Dn-destination Shift/Rotate table shape supports.
This is a completion of one well-defined sub-family, not of the
Shift/Rotate mnemonics overall - `.B`/`.W` sizes, the register-count
form (shift/rotate by a value held in a Dn register instead of a
quick immediate), and every Memory `<ea>` destination form remain
entirely unscoped, each its own future Release.

See `specs/roxl_roxr_semantics.md` for the full instruction-semantics
treatment.
