# R0247 — Release-Specific Documentation

R0247 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `rol,32,s`/`ror,32,s`
reference handlers — instruction semantics (documented in
`specs/rol_ror_semantics.md`), not a dispatch-mechanism or module-
boundary change.

## Why X's own independence needed a two-sided test, not one

It would have been easy to write a single test proving "X ends up
matching C" (since in many of the operand values chosen for other
tests, X's own starting value and the new C value might coincide) and
mistake that for proof that Rotate behaves like Shift. Two dedicated
tests per mnemonic - one where X starts clear and C ends up SET, one
where X starts SET and C ends up clear - are the minimum needed to
positively demonstrate X is genuinely orthogonal to C for this
instruction family, ruling out both "X silently mirrors C" and "X gets
cleared unconditionally" as plausible-looking but wrong
implementations.

## Why this Release's own encoding cross-check included a value outside its own scope

The `specs/rol_ror_semantics.md` derivation cross-checks `tt = 10`
(`ROXL.L #1,D0 = 0xE390`, Rotate-through-Extend) even though ROXL/ROXR
are explicitly out of this Release's own scope. Confirming that value
independently validates the `tt` field's own ordering
(`00`=AS, `01`=LS, `10`=ROX, `11`=RO) that this Release's own `tt = 11`
derivation depends on - a small amount of extra verification that
directly de-risks whichever Release opens ROXL/ROXR next.

See `specs/rol_ror_semantics.md` for the full instruction-semantics
treatment.
