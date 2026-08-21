# R0259 — Release-Specific Documentation

R0259 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: sixteen more rows. Every handler body reuses two already-
proven mechanisms — the register-count form's own established `.L`
three-way-branch shape (R0249-R0252) and R0258's own quick-count
`.B`/`.W` MATCH values as the base for a bit-5 substitution — combined
for the first time, not a new mechanism of its own.

## Why this Release could not simply assume R0258's own quick-count width-boundary findings would carry over unchanged

R0258 found a genuine C-level undefined-behavior hazard specific to
ASL.B's own V-flag formula at the single point where quick-count's own
maximum data value (8) equals the byte width (8). It would have been
easy to assume the register-count form — whose own count field spans a
much wider range (0-63) and therefore crosses every mnemonic's own
width boundary far more often — would harbor MORE such hazards, not
fewer. This Release did not proceed on that assumption: a fresh
numerical pre-verification program was written and run before any
handler code, covering every mnemonic at both new widths across
nineteen representative counts. It found ZERO mismatches on the first
run. This is itself informative, not merely a formality: it confirms
that R0258's own ASL.B hazard was a property of that SPECIFIC formula
(the `+1` term in ASL's own V-flag mask) colliding with that SPECIFIC
narrow range (quick-count's own 1-8 field reaching exactly 8), not a
general property of "any narrow width is dangerous" — the
register-count form's own formulas for ASL/LSL/LSR never carry that
`+1` term in their own collapse branch (which checks a FIXED bit
position, not a shift-derived one), so no equivalent hazard exists
there regardless of how often the boundary is crossed.

## Why ROL's/ROR's own "value no-op at multiple orig_shift values" needed its own dedicated two-value test design

R0251 established, for `.L`, that `orig_shift == 32` gives a value
no-op with `C` freshly recomputed — a SINGLE distinguished value
within the 0-63 range. This Release's own numerical pre-verification
revealed that at `.B`, this same phenomenon recurs at SEVEN distinct
`orig_shift` values (8, 16, 24, 32, 40, 48, 56), and at `.W`, at THREE
distinct values (16, 32, 48) — every multiple of the width within the
6-bit range. A test asserting this behavior at only one such value
would be indistinguishable from a hypothetical (incorrect)
implementation that special-cased that ONE specific `orig_shift` value
rather than genuinely implementing the periodic-reduction formula.
Each of this Release's own ROL/ROR/ROXL/ROXR tests therefore exercises
TWO separate such values, each with a DIFFERENT operand, so a
freshly-recomputed (not hardcoded) `C` value is positively
demonstrated at both.

## Why ROXL's/ROXR's own C-mirrors-X rule, not ROL's/ROR's own freshly-recomputed rule, needed re-confirming at every one of these multiple values

R0252 already established, for `.L`, that ROXL's/ROXR's own two
zero-equivalent inputs (`orig_shift == 0` and `orig_shift == 33`) do
NOT diverge — both give `C = X` unconditionally, unlike ROL's/ROR's
own freshly-recomputed-from-a-rotated-bit behavior at their own
equivalent case. This Release confirms that distinction persists at
EVERY one of ROXL's/ROXR's own several narrower-width zero-equivalent
values (not merely restated once), since a plausible but wrong
implementation could have accidentally applied ROL's/ROR's own
freshly-recomputed rule to ROXL/ROXR at some but not all of these
values, producing a subtle, hard-to-catch inconsistency the
two-distinct-value test design is specifically built to rule out.

## Why this Release marks the Dn-destination Shift/Rotate grid's own complete closure

With this freeze, `ASL`/`ASR`/`LSL`/`LSR`/`ROL`/`ROR`/`ROXL`/`ROXR`
support both count forms (quick, register) across all three sizes
(`.B`, `.W`, `.L`) for their own Dn destination — an 8×2×3 = 48-cell
grid, now fully populated and validated. The only remaining
Shift/Rotate gap is the family's own Memory `<ea>` destination form
(word-only, shift-by-1, for either count form) — recorded explicitly
in `CPU_MILESTONE_STATE.md`'s own history so the family's own near-
completion is not mistaken for total completion.

See `specs/shift_rotate_register_byte_word_semantics.md` for the full
instruction-semantics treatment.
