# R0258 — Release-Specific Documentation

R0258 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: sixteen more rows. Every handler body reuses the
already-proven "two-sided partial-width idiom" (MOVE.B/W R0009;
ADD.B/W R0013; SUB.B/W R0014; ADDQ.B/W, SUBQ.B/W's own equivalent
Releases) applied to the quick-count Shift/Rotate form's own already-
proven `.L` CCR shapes (R0245-R0248) - a data-flow width substitution,
not a new mechanism.

## Why this Release is the first in the Shift/Rotate family to surface a genuine implementation hazard, not just a wrong-answer risk

Every prior byte/word "second wave" Release in this project's history
(MOVE, ADD, SUB, CMP, AND, OR, EOR, ADDQ, SUBQ) generalized cleanly
from `.L` to `.B`/`.W` by pure width substitution, with no formula
ever approaching its own operand's full width during the substitution.
Shift/Rotate's own quick-count form is different: its own maximum
data value (8, from the "field=0 means 8" convention) EQUALS the
byte width (8) exactly. This is the first time in the project's
history that a byte/word "second wave" Release had to ask "what
happens when the shift/rotate count reaches the operand's own full
width?" - a question none of the wider `.L`/`.W` forms had ever needed
to answer, since their own quick-count maximum (8) sits comfortably
below their own widths (32, 16).

For seven of the eight mnemonics, the answer turned out to be benign
(ASR/LSL/LSR: no special formula shape at all; ROL/ROR: a value no-op
restating R0251's own register-count finding; ROXL/ROXR: not a no-op
at all, confirmed by their own `width+1`-period formula generalizing
cleanly). For ASL specifically, the answer was NOT benign: its own
V-flag formula contains a `data + 1` term that, at `data == width`,
produces a negative shift amount - undefined behavior in C, not merely
a wrong numeric result. This was caught by the standalone numerical
pre-verification program (not by manual reasoning alone), then
resolved by consulting Musashi's own reference source directly, which
turned out to already carry an explicit guard for exactly this case in
its own byte-size handler alone.

## Why Musashi's own explicit `shift < 8` guard - present in ONLY one of its three ASL size variants - was decisive evidence, not just a convenient fix

Finding a fix that produces the "expected" test result is not the same
as confirming the fix matches real 68000 hardware behavior. What made
this resolution trustworthy rather than merely convenient was that
Musashi's own reference emulator - approved under this project's own
Emu68/Musashi secondary-cross-check policy - had ALREADY encountered
and solved the identical problem, and left a visible trace of having
done so: the guard exists in `asl,8,s,.` and NOWHERE else, exactly
matching the derivation that only the byte-size variant's own width
can ever equal quick-count's own maximum data value. An independently-
arrived-at guard, present in exactly the one place theory predicts it
should be and absent everywhere theory predicts it shouldn't be, is
strong corroborating evidence rather than a borrowed answer.

## Why the ROL/ROR and ROXL/ROXR width boundaries needed their own separate treatment despite superficially resembling ASL's own

All three mnemonic families' own formulas hit `data == width` for the
first time in this Release, but the OUTCOME differs by family, and
conflating them would have been a real risk: ROL/ROR (no `+1` term)
generalizes to a clean value no-op with C freshly recomputed - no UB,
no formula change needed, but still a genuinely new observable
behavior worth its own dedicated test (mirroring R0251's own register-
count finding at a different boundary). ROXL/ROXR (also no `+1` term,
but a `width+1`-period mechanic) generalizes to something that is NOT
a no-op at all - the opposite conclusion from ROL/ROR despite an
outwardly similar formula shape. Only ASL (the sole family with a `+1`
term in its own flag formula) hits a genuine UB hazard. Each of these
three distinct outcomes is documented and tested separately in
`specs/shift_rotate_quick_byte_word_semantics.md`, rather than assumed
to generalize from one mnemonic to its siblings.

## Why two test-authoring arithmetic errors surfaced this Release, breaking an eighteen-Release clean streak

Both errors (in `test_cpu_asr.c`'s own misdecode test and
`test_cpu_roxl.c`'s own width-boundary test) were my own hand-computed
expected values, not defects in the numerically pre-verified handler
implementations. This is recorded plainly in the Release Document's
own Section 9 and `specs/validation_strategy.md`, rather than omitted
now that the suite passes cleanly - the project's own standing
practice is to document what actually happened during validation, not
only the final clean state.

See `specs/shift_rotate_quick_byte_word_semantics.md` for the full
instruction-semantics treatment.
