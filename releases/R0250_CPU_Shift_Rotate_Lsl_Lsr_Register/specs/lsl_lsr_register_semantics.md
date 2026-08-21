# Technical Specification — LSL/LSR Dx,Dy Semantics (Register-Count)
Release: R0250_CPU_Shift_Rotate_Lsl_Lsr_Register

## Objective
Derive `LSL`/`LSR Dx,Dy`'s encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience"), for the register-count,
Dn-destination, `.L`-size-only form.

## Encoding

```
LSL.L Dx,Dy: 1110 xxx 1 10 1 01 yyy
LSR.L Dx,Dy: 1110 xxx 0 10 1 01 yyy
```

Identical to ASL's/ASR's own R0249 shape except `tt` (bits 4-3) = `01`
(Logical) instead of `00` (Arithmetic).

`AM_CPU_OPCODE_LSL_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_LSL_L_DN_R_MATCH = 0xE1A8` (the quick-form's own MATCH,
`0xE188`, with bit 5 set).
`AM_CPU_OPCODE_LSR_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_LSR_L_DN_R_MATCH = 0xE0A8` (`0xE088 | 0x0020`).

## The SAME three-way branch shape as ASL/ASR - re-confirmed, not assumed

Musashi's own `lsl,32,r`/`lsr,32,r` handlers show the identical
three-way structure R0249 established for ASL/ASR:

1. `count == 0`: destination unchanged, `C` cleared, `X` UNTOUCHED,
   `N`/`Z` from the original value, `V` clear.
2. `1 <= count < 32`: reuses the quick-count form's own proven
   result/`C`/`X` formulas.
3. `count >= 32`: result collapses to `0`.

This shape was NOT assumed to transfer merely because the table shape
matches - each branch was independently re-read from Musashi's own
LSL/LSR-specific handlers before being coded.

## V is ALWAYS CLEAR, in every branch, for both mnemonics

Confirmed via Musashi's own unconditional `FLAG_V = VFLAG_CLEAR` in
both `lsl,32,r` and `lsr,32,r`, in EVERY branch including `count >=
32` - a genuine difference from ASL's own R0249 shape, where `V`
collapses to an "original value nonzero" test at `count >= 32`. LSL
never performs any top-bits-identical or nonzero check at all.

## LSL's own `count >= 32` C/X: matches ASL's own count-sensitive shape

`C`/`X` read bit 0 of the ORIGINAL value only when `count == 32`
EXACTLY (`FLAG_X = FLAG_C = ((shift == 32 ? src & 1 : 0)) << 8` in
Musashi's own source); unconditionally clear for any count strictly
greater than 32.

## LSR's own `count >= 32` C/X: genuinely DIFFERENT from ASR's own R0249 shape

`C`/`X` read bit 31 of the ORIGINAL value only when `count == 32`
EXACTLY (`FLAG_X = FLAG_C = (shift == 32 ? GET_MSB_32(src)>>23 : 0)` -
`GET_MSB_32` extracts bit 31; the `>>23` is Musashi's own internal
flag-representation shift, equivalent to a plain bit-31 test);
unconditionally clear for any count strictly greater than 32.

This is the OPPOSITE of ASR's own R0249 finding, where the sign bit
governs `C`/`X` identically for EVERY count `>= 32` (not just `count
== 32` exactly). The reason is structural, not arbitrary: ASR's own
result at `count >= 32` is either `0` or `0xFFFFFFFF` depending on the
sign, so there is a persistent "sign state" for `C`/`X` to keep
tracking at any count past 32. LSR's own result at `count >= 32` is
ALWAYS `0` regardless of the original value - there is no persistent
state left to track once the count moves past the single exact point
(`32`) where the top bit is still meaningfully "the last bit shifted
out." Proven with a dedicated test using `count = 40` and an operand
with bit 31 set, confirming `C`/`X` clear despite what a
naively-ASR-mirrored implementation would predict.

## Independent verification performed before any handler code was written

The same 1152-case numeric cross-check methodology R0249 established:
closed-form formulas for both LSL and LSR compared against an
independently-coded bit-by-bit reference implementation, across all 64
possible `count` values, 9 representative 32-bit operand patterns, and
both directions. Zero mismatches.

## Register-field roles, same-register handling: identical to ASL/ASR

No new mechanism beyond the CCR-formula re-derivation itself. The same
"read all inputs before writing any output" discipline (proven for
`LSL.L D3,D3`/`LSR.L D3,D3`) and register-field roles (bits 11-9 = the
count-source register, bits 2-0 = the destination) carry over
unchanged.

## No fallible operation

Both forms operate purely on registers - no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, against the quick-count form and against the sibling mnemonic

Confirmed by dedicated regressions: a quick-count-shaped opcode
(bit 5 = 0) still decodes as a quick shift; LSL's own and LSR's own
real register-count opcodes (differing only in `d`, bit 8) each decode
through their own handler.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0xE1A8`/`0xE0A8` before
writing any code.

## Why the remaining four register-count mnemonics were NOT batched here too

This Release's own Gate 0 consulted Musashi's own `rol,32,r`/
`ror,32,r`/`roxl,32,r`/`roxr,32,r` handlers to check whether the
three-way branch shape generalizes further. It does NOT: ROL's/ROR's
own register-count form uses a genuinely different TWO-way branch
(`orig_shift != 0` vs `== 0`), with the effective rotation amount
reduced modulo 32 via `shift = orig_shift & 31` rather than a distinct
`count >= 32` collapse branch - and a subtle distinction between
`orig_shift == 0` (a true no-op, `C` cleared unconditionally) and
`orig_shift == 32` (the VALUE is unchanged, since rotating by a full
32 is a value no-op, but `C` is still FRESHLY RECOMPUTED from a
full-rotation formula, unlike the true no-op case). ROXL's/ROXR's own
register-count form likely introduces yet another distinct shape given
the 33-bit rotation period (32 data bits plus `X`). Given this
genuinely different architecture, ROL/ROR and ROXL/ROXR are
deliberately deferred to their own future Release(s), per the
Optimization Protocol's own "scope conservatively when genuinely new
architecture is introduced" guidance.

## What remains deferred

The remaining four register-count Shift/Rotate mnemonics (ROL/ROR,
ROXL/ROXR). `.B`/`.W` sizes for the register-count form. Every Memory
`<ea>` destination form.
