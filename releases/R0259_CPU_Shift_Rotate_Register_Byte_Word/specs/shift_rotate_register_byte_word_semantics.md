# Technical Specification — Shift/Rotate Register-Count Byte/Word Semantics
Release: R0259_CPU_Shift_Rotate_Register_Byte_Word

## Objective
Derive the encoding and CCR effects of `ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
ROXR .B/.W Dx,Dy` precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience"), with every width-boundary case re-derived rather than
assumed to mirror the quick-count form's own R0258 findings.

## Encoding: bit-5 substitution on top of R0258's own quick-count base

`MATCH = <quick-count .B/.W MATCH, R0258> | 0x0020` — the same bit-5
register-count flag substitution R0249 already established converting
`.L` quick-count into `.L` register-count, reapplied here to R0258's
own `.B`/`.W` base values instead. `MASK = 0xF1F8` unchanged (only the
count-source register field, bits 11-9, is wildcarded). Bit 5 sits
INSIDE `MASK`, so quick-count and register-count opcodes for the same
mnemonic/size can never collide by construction — the same argument
R0249's own header comment already made for `.L`, restated here.

## The count field: same 6-bit mask at every size, confirmed not narrowed

`orig_shift = cpu->d[reg_count] & 0x3F` — identical at `.B`, `.W`, and
`.L`. Confirmed directly from Musashi's own `asr,8,r,.`/`lsr,8,r,.`/
`ror,8,r,.`/`roxr,8,r,.` handlers, each reading `DX & 0x3f` verbatim,
identical to their own `,32,r,.` siblings. This was worth confirming
explicitly rather than assuming: a narrower destination could
plausibly (though incorrectly) narrow its own count field too, and
Musashi's own source rules that out directly.

## Why this Release's own width-boundary territory is genuinely wider than R0258's own

Quick-count's own data field ranges 1-8 always; at `.B` (width 8),
this reaches the width boundary at exactly one point (`data == 8`).
Register-count's own field ranges 0-63; at `.B`, EVERY count from 8
through 63 is at or beyond the width, and at `.W` (width 16), every
count from 16 through 63 is at or beyond the width. This is not
merely "the same boundary, encountered more often" — for ROL/ROR/
ROXL/ROXR specifically, whose own periodic-reduction formulas can
return to a zero-equivalent state at MULTIPLE distinct count values
within this wide range, the register-count form's own width-8/16
boundary genuinely exercises territory the quick-count form's own
narrow 1-8 field could never reach at all.

## ASL/LSL/LSR: the `.L` form's own count==width-gated collapse, reconfirmed unchanged at each new width

`count < width`: the general formula (unchanged in shape from `.L`,
substituting `width` for `32`). `count >= width`: result collapses to
0; `C`/`X` are gated on `count == width` EXACTLY (a single, fixed bit
of the original value — bit 0 for ASL/LSL, bit `width-1` for LSR) and
cleared unconditionally for any `count > width`. This is the SAME
asymmetry already established at `.L` (R0249/R0250's own
`count == 32`-gated finding) — re-derived here at `width = 8`/`16`
rather than assumed, and confirmed via the numerical pre-verification
program to hold with zero mismatches at every tested count in
`{8,9,...,63}` (`.B`) and `{16,17,...,63}` (`.W`). ASL's own V-flag
additionally reduces to "the original value was nonzero" for the
ENTIRE `count >= width` region, unconditional on the exact count —
unchanged from `.L`.

## ASR: the established asymmetry, reconfirmed via Musashi at the narrower widths

`count < width`: the general sign-extending formula. `count >= width`:
collapses to all-1s (if the original value was negative) or all-0s
(if not), with `C`/`X` gated UNCONDITIONALLY on the original sign
alone — NOT on `count == width` exactly, unlike ASL/LSL/LSR. This
genuine asymmetry was already established at `.L` (R0249); this
Release directly reconfirms it holds unchanged at `.B`/`.W` via
Musashi's own `asr,8,r,.` handler, whose own `count >= width` branch
checks only `GET_MSB_8(src)` — never the exact shift value — matching
the `.L` form's own shape exactly, substituting only the width.

## ROL/ROR: periodic reduction, now reaching its own zero-equivalent case at SEVERAL distinct orig_shift values

`effective_shift = orig_shift & (width - 1)` (`& 0x07` for `.B`,
`& 0x0F` for `.W` — `width` is a power of 2, so a bitmask suffices,
generalizing the `.L` form's own `& 0x1F`), confirmed directly via
Musashi's own `ror,8,r,.` handler (`shift = orig_shift & 7`). When the
reduced `effective_shift` is itself 0, the destination is a VALUE
no-op but `C` is FRESHLY RECOMPUTED from a fixed bit of the original
value (bit 0 for ROL, bit `width-1` for ROR) — restating R0251's own
`orig_shift == 32` finding. The genuinely new fact this Release
establishes: for `.L`, `effective_shift == 0` is reachable at EXACTLY
ONE nonzero `orig_shift` value within the 0-63 range (32 itself,
since `32 & 0x1F == 0`). For `.B`, it is reachable at SEVEN distinct
nonzero values (8, 16, 24, 32, 40, 48, 56 — every multiple of 8 up to
56); for `.W`, at THREE distinct nonzero values (16, 32, 48). Proven
with dedicated tests at two separate such values per size (not just
one), each with a DIFFERENT operand so the freshly-recomputed `C`
differs between the two calls, positively demonstrating that `C` is
genuinely recomputed per call rather than accidentally carried over
or hardcoded from a single tested case.

## ROXL/ROXR: periodic reduction via width+1, likewise reaching its own zero-equivalent case at multiple values — but with a distinct C rule from ROL/ROR

`effective_shift = orig_shift % (width + 1)` (`% 9` for `.B`, `% 17`
for `.W`, generalizing the `.L` form's own `% 33`), confirmed directly
via Musashi's own `roxr,8,r,.`/`roxr,16,r,.` handlers (`shift =
orig_shift % 9` / `% 17` respectively). When `effective_shift == 0`
(reachable at `orig_shift` = 0, 9, 18, 27, 36, 45, 54, 63 for `.B` —
eight values including zero; 0, 17, 34, 51 for `.W`), `C` simply
MIRRORS `X`'s own current value — it is NEVER freshly recomputed from
a rotated bit, unlike ROL's/ROR's own equivalent no-op case. This is
the SAME distinction R0252 already established at `.L` (its own two
zero-equivalent inputs, 0 and 33, do not diverge — both give `C =
X` unconditionally) — this Release confirms the distinction persists
at every one of the several narrower-width zero-equivalent values,
not merely restated once.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all sixteen of this
Release's own new MATCH values before writing any code.

## MILESTONE: the Dn-destination Shift/Rotate encoding grid is complete

With this Release, all 8 mnemonics × 2 count forms (quick, register)
× 3 sizes (`.B`, `.W`, `.L`) are implemented and validated for Dn
destinations. Memory `<ea>` destination forms (word-only, shift-by-1,
for either count form) remain the family's own only unimplemented
addressing surface.
