# Technical Specification — ROXL/ROXR Dx,Dy Semantics (Register-Count)
Release: R0252_CPU_Shift_Rotate_Roxl_Roxr_Register

## Objective
Derive `ROXL`/`ROXR Dx,Dy`'s encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience"), for the register-count,
Dn-destination, `.L`-size-only form.

## Encoding

```
ROXL.L Dx,Dy: 1110 xxx 1 10 1 10 yyy
ROXR.L Dx,Dy: 1110 xxx 0 10 1 10 yyy
```

Same `1110 ccc d ss i tt rrr` table shape ASL's/ASR's/LSL's/LSR's/
ROL's/ROR's own register-count form established, with `tt = 10`
(Rotate through Extend).

`AM_CPU_OPCODE_ROXL_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROXL_L_DN_R_MATCH = 0xE1B0` (the quick-form's own
MATCH, `0xE190`, with bit 5 set).
`AM_CPU_OPCODE_ROXR_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROXR_L_DN_R_MATCH = 0xE0B0` (`0xE090 | 0x0020`).

## GENUINELY DIFFERENT ARCHITECTURE from BOTH prior register-count shapes

Re-derived directly from Musashi's own `roxl,32,r`/`roxr,32,r`
reference handlers (non-64-bit fallback branch, for a clearer
bit-by-bit derivation):

```c
uint orig_shift = DX & 0x3f;
uint shift = orig_shift % 33;   /* 33-bit period, NOT 32 */
uint src = *r_dst;
uint res = /* 33-bit rotate-through-X formula, see below */;
uint new_x_flag = /* single-bit formula, see below */;

if (orig_shift != 0)
    USE_CYCLES(...);

if (shift != 0) {
    *r_dst = res;
    FLAG_X = (new_x_flag != 0) << 8;
} else {
    res = src;   /* value no-op */
}
FLAG_C = FLAG_X;   /* C ALWAYS mirrors X, in every branch */
FLAG_N = NFLAG_32(res);
FLAG_Z = res;
FLAG_V = VFLAG_CLEAR;
```

### The rotation's own period is 33, not 32

Because the rotation is 33-bit (32 data bits plus X, matching the
quick-count form's own R0248 finding), the effective rotation amount
is `effective_shift = orig_shift % 33` - NOT `& 0x1F` (mod 32) the way
ROL's/ROR's own register-count form (R0251) reduces its own plain
32-bit rotation.

### Only ONE no-op condition, unlike ROL/ROR's own two-branch-with-divergence shape

`effective_shift == 0` happens for BOTH `orig_shift == 0` (the natural
zero) AND `orig_shift == 33` (the only other multiple of 33 reachable
within the `Dx & 0x3F` range of 0-63, since `66` exceeds that range).
BOTH cases leave the destination COMPLETELY UNCHANGED, and in BOTH
cases `C` simply mirrors `X`'s own CURRENT value (`FLAG_C = FLAG_X`
unconditionally, in every branch of this instruction - not cleared,
and not recomputed from a bit of the operand the way `orig_shift ==
32` recomputes `C` for ROL/ROR).

This is the OPPOSITE of ROL's/ROR's own R0251 finding, where
`orig_shift == 0` (true no-op, `C` cleared) and `orig_shift == 32`
(value no-op, `C` freshly recomputed from a bit of the original value)
were genuinely DIFFERENT cases that merely happened to produce the
same destination value. For ROXL/ROXR, the two zero-equivalent inputs
are truly EQUIVALENT in every observable respect - proven with a
dedicated same-value test pair per mnemonic (using the SAME operand
and the SAME starting X across both `orig_shift` values) confirming
`C` matches in both cases, then repeated with the opposite starting X
to rule out an implementation that unconditionally sets or clears `C`
regardless of X's own current value.

### For effective_shift in 1..32, the quick-count form's own mechanic generalizes unchanged

The same "old X rotates in as an input, new C/X are set together from
the bit rotated out" mechanic ROXL's/ROXR's own quick-count R0248
established applies unchanged, generalized from a fixed `data` of 1-8
to any `effective_shift` of 1-32:

```c
/* ROXL */
lower_value = (old_x << (shift - 1)) | ((a >> (32 - shift)) >> 1);
result      = (shift == 32) ? lower_value : ((a << shift) | lower_value);
new_x       = bit (32 - shift) of a;

/* ROXR */
upper_mask  = (shift == 32) ? 0xFFFFFFFF : ((1 << (shift - 1)) - 1);
upper_value = ((a & upper_mask) << 1) | old_x;
result      = (shift == 32) ? upper_value : ((a >> shift) | (upper_value << (32 - shift)));
new_x       = bit (shift - 1) of a;
```

The `shift == 32` special case avoids shifting a 32-bit value by 32
(undefined behavior in C) while remaining mathematically identical to
the general formula's own limiting case - confirmed by the numeric
cross-check below, which explicitly includes `shift = 32` in its own
sweep.

### V is ALWAYS CLEAR

Confirmed via Musashi's own unconditional `FLAG_V = VFLAG_CLEAR`.

## Independent verification performed before any handler code was written

A standalone 1152-case numeric cross-check: the closed-form formulas
above (generalized to `shift` in `1..32`, NOT just the quick-count
form's own `1..8`) compared against an independently-coded bit-by-bit
reference implementation (a literal "rotate through X one bit at a
time, `shift` times" loop) across all 32 possible `shift` values times
both starting `X` values times 9 representative 32-bit operand
patterns, for both directions. Zero mismatches - this specifically
extends R0248's own quick-count verification (which only exercised
`data` up to 8) to the full `1..32` range this Release's own register-
count form requires, including the `shift == 32` boundary.

## Register-field roles, same-register handling: identical to prior register-count Releases

No new mechanism beyond the CCR-formula re-derivation. The same "read
all inputs before writing any output" discipline (proven for
`ROXL.L D3,D3`/`ROXR.L D3,D3`) and register-field roles carry over
unchanged.

## No fallible operation

Both forms operate purely on registers - no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, against the quick-count form and against every sibling mnemonic

Confirmed by dedicated regressions: a quick-count-shaped opcode
(bit 5 = 0) still decodes as a quick rotate-through-X; ROXL's own and
ROXR's own real register-count opcodes (differing only in `d`, bit 8)
each decode through their own handler; ROL's/ROR's own real
register-count opcodes (differing only in `tt`, bits 4-3) still decode
through THEIR OWN handlers, confirming they are not misdecoded as
ROX's own rotate-through-X effect.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0xE1B0`/`0xE0B0` before
writing any code.

## MILESTONE: the entire register-count Shift/Rotate family is now complete

With this Release, ASL/ASR (R0249), LSL/LSR (R0250), ROL/ROR (R0251),
and ROXL/ROXR (R0252, this Release) together complete every `tt` value
the register-count, `.L`-size, Dn-destination Shift/Rotate table shape
supports - the register-count counterpart to the quick-count family's
own R0245-R0248 completion.

## What remains deferred

`.B`/`.W` sizes for the register-count form. Every Memory `<ea>`
destination form.
