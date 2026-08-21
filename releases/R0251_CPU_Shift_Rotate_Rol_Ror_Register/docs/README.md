# R0251 — Release-Specific Documentation

R0251 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `rol,32,r`/`ror,32,r`
reference handlers — instruction semantics (documented in
`specs/rol_ror_register_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why this Release exists as its own dedicated scope, unlike R0250's own LSL/LSR batch

R0250 batched LSL/LSR together because its own Gate 0 confirmed they
share ASL's/ASR's own three-way branch shape. That SAME Gate 0
research also read Musashi's own `rol,32,r`/`ror,32,r` handlers ahead
of time and found they do NOT share that shape - Rotate's own
periodicity collapses the "count >= 32" branch entirely, replacing it
with a simple modulo-32 reduction, but introduces its own subtlety (the
`orig_shift == 32` special state) that has no analogue in any Shift
mnemonic. Rather than force ROL/ROR into R0250's own batch on the
assumption that "it's still a rotate, so it should be similar to
ROL's/ROR's own quick-count shape instead," this Release gives the
genuinely new architecture its own dedicated Gate 0-through-Gate 5
treatment, matching the Optimization Protocol's own core discipline:
scope by what the ACTUAL architecture requires, not by mnemonic-family
resemblance alone.

## Why the `orig_shift == 0` vs. `orig_shift == 32` divergence needed a same-value test pair, not a same-branch assumption

It would have been easy to write a single test using `orig_shift == 0`
and mentally believe it also validates `orig_shift == 32`'s own
behavior, since BOTH produce the same (unchanged) destination value.
The `C` flag is where they diverge, and that divergence is invisible
unless both cases are tested using the SAME destination value - if
different operands were used for the two tests, a bug that
accidentally shared the `orig_shift == 0` case's own C-clearing logic
for `orig_shift == 32` too could still coincidentally pass, since
different operands would produce different "expected" C values anyway
that might happen to line up. Using the IDENTICAL operand across both
tests removes that risk entirely: the ONLY variable between the two
test instructions is the count register's own value (`0` vs. `32`),
so any C divergence observed can only be attributed to that.

## Why the numeric cross-check used a "the long way" reference implementation, not a shortcut

R0245-R0250's own numeric cross-checks all compared a closed-form
formula against ANOTHER closed-form-ish reference (e.g. an iterative
single-bit-shift loop that still assumed the shift count could simply
be capped or reduced beforehand). For this Release, the reference
implementation deliberately performs the rotation `orig_shift` times
literally - without ANY modulo-32 reduction applied to the loop bound
itself - specifically so that the cross-check also validates the
periodicity assumption (`rotating N times == rotating N mod 32 times`)
rather than taking it as given. This is a stronger form of independent
verification than the prior Releases' own cross-checks needed, since
periodicity is itself the crux of this Release's own genuinely new
architecture.

See `specs/rol_ror_register_semantics.md` for the full
instruction-semantics treatment.
