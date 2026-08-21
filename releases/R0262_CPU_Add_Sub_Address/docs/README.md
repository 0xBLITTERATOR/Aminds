# R0262 — Release-Specific Documentation

R0262 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: forty-eight more rows, distinguished from ADD's/SUB's own
existing rows purely by an opmode value neither family ever used.

## Why "shares MOVEA's own addressing pattern" does not mean "shares MOVEA's own everything"

It would have been easy, after R0261's own MOVEA landing, to treat
ADDA/SUBA as a mechanical copy-paste: same source forms, same
An-as-destination shape, therefore probably the same CCR behavior and
the same sign-extension formula too. This Release deliberately did
NOT make that leap. Each of the three genuinely distinct questions -
does it set flags, is the source or the result sign-extended, what
happens when source and destination coincide - was independently
re-derived from Musashi's own source. Two of the three turned out to
match MOVEA's own shape (no flags; and no genuinely new addressing
computation); one did not (sign-extension applies to the source
operand feeding an accumulation, not to a final overwritten value);
and a fourth question that doesn't even apply to MOVEA at all (the
same-register ordering) had to be answered from first principles. This
is the concrete value of the project's own "re-derive, don't assume"
discipline: a plausible-looking shortcut (assume ADDA/SUBA mirror
MOVEA in every respect) would have been WRONG in at least one place,
and this Release's own process was built to catch that rather than
discover it later.

## Why CMPA was deliberately excluded, not merely deferred out of caution

CMPA shares the identical encoding shape and addressing reuse
opportunity ADDA/SUBA do - it would have been just as "safe" by that
measure to include it in this Release. It was excluded anyway, because
its own CCR behavior is genuinely different (it sets N/Z/V/C like
ordinary CMP, confirmed via Musashi's own `cmpa` handlers) - conflating
it with ADDA's/SUBA's own no-flags-at-all shape in the same Release
would have either forced an awkward per-mnemonic branch in this
Release's own otherwise-uniform batch, or risked the CCR question being
under-examined for CMPA specifically because ADDA's/SUBA's own answer
was already "nothing to do." Keeping CMPA as its own future Release
lets its own genuinely different CCR derivation get the same dedicated
attention ADDA's/SUBA's own no-flags claim received here.

## Why fifty pre-existing tests across TWO files needed updating, and how the second file's own failures were initially hidden

`test_cpu_add.c` and `test_cpu_sub.c` each carry 25 tests asserting an
ADDA/SUBA-shaped opcode is rejected - both genuinely needed the same
treatment R0261 already gave `test_cpu_move.c`. The first `verify` run
after implementing the handlers showed 50 failures, but ALL from
`test_cpu_add.c` - `test_cpu_sub.c`'s own equivalent failures were
silently absent from that output. This was not because SUB was
unaffected; it was because the `verify` target's own chained `COMMAND`
sequence stops at the first command returning a nonzero exit code, and
`test_cpu_add`'s own failing run (25 failed tests) aborted the whole
chain before `test_cpu_sub` was ever executed. Recognizing this -
rather than concluding "only ADD needed fixing" - required checking
`test_cpu_sub.c`'s own source directly for the same `OPCODE_SUBA_*`
constant pattern BEFORE declaring the regression fully resolved, which
is exactly what happened: `test_cpu_sub.c` was found to need the
identical 25-test update, applied, and only THEN did a full `verify`
run confirm zero remaining regressions across the entire suite.

## Why the same-register ordering test uses an explicit, unambiguous expected value

`ADDA.L (A0)+,A0`'s own correct result depends on which of two
plausible orderings real hardware uses (pre- or post-increment base).
A test using operand values where both orderings happen to produce the
SAME final result would pass regardless of which ordering the
implementation actually uses, silently failing to test the thing it
claims to test. Both `test_adda_w_pi_same_register_for_source_and_
destination` and its own SUBA equivalent were deliberately constructed
with values where the two possible orderings diverge, so a wrong
implementation would produce an observably different, wrong number.

See `specs/adda_suba_semantics.md` for the full instruction-semantics
treatment.
