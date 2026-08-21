# Technical Specification — Shift/Rotate Quick-Count Byte/Word Semantics
Release: R0258_CPU_Shift_Rotate_Quick_Byte_Word

## Objective
Derive the encoding and CCR effects of `ASL/ASR/LSL/LSR/ROL/ROR/ROXL/
ROXR .B/.W #<data>,Dn` precisely enough to implement and test them
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience"), including a full accounting of every width-boundary
edge case the byte form's own narrow width introduces.

## Encoding: pure size-field substitution

The shift/rotate opcode word's own `ss` field (bits 7-6) already
encodes size in every `.L` MATCH constant frozen at R0245-R0248: `00`
= byte, `01` = word, `10` = long. Substituting `00`/`01` for `10`
gives each new MATCH directly: `.B` = `.L` MATCH `- 0x80`, `.W` = `.L`
MATCH `- 0x40`. Verified by hand-decomposing every `.L` MATCH bit by
bit (e.g. `0xE180` = `1110 000 1 10 0 00 000`: bits 15-12 = `1110`,
`ccc` = `000`, `d` = `1`, `ss` = `10`, `i` = `0`, `tt` = `00`, `rrr` =
`000`) before applying the substitution, not merely pattern-matched
against the arithmetic-hex difference. `MASK = 0xF1F8` is unchanged
for every one of the sixteen new constants (only the count/register
field, bits 11-9, is wildcarded, identical to every `.L` quick-count
MASK already established).

## Width substitution: the "two-sided partial-width idiom," applied identically to every mnemonic

Each `.L` handler's own formula generalizes to `.B`/`.W` by replacing
every occurrence of the literal `32u` with `8u`/`16u`, and every
`0xFFFFFFFFu` mask with `0xFFu`/`0xFFFFu`. The narrow-width result is
computed, then merged back into the destination register's own
UNAFFECTED upper bits (`cpu->d[reg] = (cpu->d[reg] & ~mask) |
(result & mask)`) - the exact idiom already used identically at
MOVE.B/W, ADD.B/W, SUB.B/W, ADDQ.B/W, SUBQ.B/W. N/Z are computed from
a properly SIGN-EXTENDED 32-bit widening of the narrow result (e.g.
`(uint32_t)(int32_t)(int8_t)result`), matching every prior partial-
width handler's own established `set_nz_flags` calling convention.

## The genuinely new question this Release had to answer: what happens at data == width?

Quick-count's own maximum data value is 8 (field 0, the project's own
established "field=0 means 8" convention). For `.L` (width 32) and
`.W` (width 16), 8 is always comfortably below the width - every
formula's own shift amounts stay well clear of the type's own bit
width, and no prior Release ever had to consider what happens when
the shift count equals the operand's own width. `.B` (width 8) is the
first case in this entire family where data CAN equal the width
exactly. This Release re-derives, per mnemonic, what happens at this
boundary - not by assumption, but by numerical pre-verification
against an independent bit-by-bit reference, followed by direct
consultation of Musashi's own reference source wherever the
pre-verification surfaced a divergence.

### ASL.B: a genuine C-level undefined-behavior hazard, resolved via Musashi

ASL's own V-flag formula is `top_bits_mask = mask << (width - (data +
1))`. At `data == width == 8`: `width - (data + 1) = 8 - 9 = -1` - an
undefined NEGATIVE shift amount in C, not merely a wrong numeric
result. This was the ONLY mismatch out of 2304 numerically
pre-verified cases (8 mnemonics x 2 widths x count 1-8 x nine operand
patterns x both `X`-starting-states) against an independent bit-by-bit
"long way" reference, caught BEFORE any handler code was written.

Musashi's own `asl,8,s,.` reference handler (the ONLY one of its three
size variants - `,8,`/`,16,`/`,32,` - to do so) carries an explicit
`&& shift < 8` guard on its own V-flag comparison:

```c
FLAG_V = (!(src == 0 || (src == m68ki_shift_8_table[shift + 1] && shift < 8)))<<7;
```

The `,16,s,.` and `,32,s,.` variants have NO such guard - because their
own widths (16, 32) always exceed quick-count's own max data (8), so
the boundary never arises for them. This confirms the boundary is a
REAL, size-specific hardware fact Musashi's own authors already had to
special-case, not an artifact of this codebase's own implementation
choices.

`handle_asl_b_dn` therefore branches explicitly: for `data < 8`, the
general top-bits-mask formula (unchanged in shape from `.L`/`.W`); for
`data == 8` (reachable only here), overflow is set whenever the
ORIGINAL value is nonzero at all - directly matching Musashi's own
bypassed all-ones comparison. Proven with a dedicated test using
`0xFF` (a value whose every bit is identical) - the value for which
the ORDINARY "all bits equal means V clear" rule would give the WRONG
answer (V should be SET, since the sign flips exactly once, on the
rotation's own final single-bit step, even though the value looks
"uniform").

### ROL.B/ROR.B: a value no-op with C freshly recomputed - restating R0251's own register-count finding at a new boundary

Rotating an 8-bit value by its own full width (8) returns every bit
to its own original position - the destination's own value is
genuinely unchanged. But `C` is NOT simply cleared on this "no-op":
it is freshly recomputed from whichever ORIGINAL bit rotates through
the carry position on the rotation's own FINAL single-bit step - bit 0
for ROL (the bit that, after 8 single-bit left-rotations, has cycled
all the way around to be the last one passing through the carry
position), bit 7 for ROR (the mirror-image bit for a rightward
rotation). This is the SAME finding R0251 already established for the
REGISTER-count form's own `count == 32` case, restated here for the
quick-count form's own distinct byte-width boundary - confirmed
independently via the numerical pre-verification (zero mismatches;
ROL's/ROR's own formulas involve no `+1` term the way ASL's own does,
so they generalize cleanly with no UB hazard).

### ROXL.B/ROXR.B: explicitly NOT a value no-op, unlike ROL/ROR

ROXL's/ROXR's own rotation period is `width + 1` (the `width` data
bits PLUS `X`) - 9 for a byte, not 8. `data == 8` is therefore only 8
of the 9 steps in a full period: the value genuinely changes, unlike
ROL's/ROR's own width-exact no-op. Confirmed via the numerical
pre-verification (their own `+1`-free formula shape - `lower_value =
(old_x << (data-1)) | ((a >> (width-data)) >> 1)` for ROXL, the
mirror for ROXR - generalizes cleanly to `data == width` without
hitting undefined behavior, unlike ASL's own `+1`-bearing formula) and
proven with a dedicated test showing the post-rotation value differs
from the pre-rotation value.

## Every other CCR fact re-confirmed unchanged from the `.L` quick-count establishment

ASR/LSL/LSR: no `+1`-bearing formula, no boundary special-casing
needed at any size (confirmed by the numerical pre-verification: zero
mismatches for these three mnemonics at any width/data combination).
LSR's own zero-fill (vs. ASR's own sign-fill) convention is unchanged.
ROL's/ROR's own `X`-untouched, V-always-clear convention is unchanged.
ROXL's/ROXR's own X-rotation-in, V-always-clear convention is
unchanged.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for all sixteen of this
Release's own new MATCH values before writing any code.
