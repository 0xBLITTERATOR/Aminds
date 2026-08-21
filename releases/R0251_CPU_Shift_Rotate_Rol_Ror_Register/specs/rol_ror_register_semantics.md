# Technical Specification — ROL/ROR Dx,Dy Semantics (Register-Count)
Release: R0251_CPU_Shift_Rotate_Rol_Ror_Register

## Objective
Derive `ROL`/`ROR Dx,Dy`'s encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience"), for the register-count,
Dn-destination, `.L`-size-only form.

## Encoding

```
ROL.L Dx,Dy: 1110 xxx 1 10 1 11 yyy
ROR.L Dx,Dy: 1110 xxx 0 10 1 11 yyy
```

Same `1110 ccc d ss i tt rrr` table shape ASL's/ASR's/LSL's/LSR's own
register-count form established, with `tt = 11` (Rotate) instead of
`00`/`01`.

`AM_CPU_OPCODE_ROL_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROL_L_DN_R_MATCH = 0xE1B8` (the quick-form's own MATCH,
`0xE198`, with bit 5 set).
`AM_CPU_OPCODE_ROR_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROR_L_DN_R_MATCH = 0xE0B8` (`0xE098 | 0x0020`).

## GENUINELY DIFFERENT ARCHITECTURE from ASL/ASR/LSL/LSR's own register-count form

R0250's own Gate 0 already surfaced this by reading Musashi's own
`rol,32,r`/`ror,32,r` handlers before committing to its own LSL/LSR-
only scope. This Release re-confirms and implements that finding.

### Only a two-way branch, not three

```c
uint orig_shift = DX & 0x3f;
uint shift = orig_shift & 31;   /* periodicity reduction */
uint res = ROL_32(src, shift);  /* or ROR_32 */

if (orig_shift != 0) {
    *r_dst = res;
    FLAG_C = /* single-bit formula, see below */;
    FLAG_N = NFLAG_32(res);
    FLAG_Z = res;
    FLAG_V = VFLAG_CLEAR;
    return;
}

FLAG_C = CFLAG_CLEAR;
FLAG_N = NFLAG_32(src);
FLAG_Z = src;
FLAG_V = VFLAG_CLEAR;
```

Unlike ASL/ASR/LSL/LSR, there is no separate `count >= 32` branch at
all. Rotating a 32-bit value by any exact multiple of 32 is a value
no-op (the bits simply cycle back to where they started), so the
ONLY reduction needed is `shift = orig_shift & 31` before rotating -
no distinct "collapse to a fixed result" behavior like the Shift
mnemonics require, since Rotate never loses any bits.

### The subtle `orig_shift == 32` special state

`orig_shift & 31` maps BOTH `orig_shift == 0` and `orig_shift == 32`
to `shift == 0`. But only `orig_shift == 0` takes the `else` branch
above (`orig_shift != 0` is FALSE only there). `orig_shift == 32`
takes the FIRST branch (`orig_shift != 0` is TRUE), computing
`res = ROL_32(src, 0) = src` (a value no-op, IDENTICAL RESULT to the
`orig_shift == 0` case) but FRESHLY COMPUTING `C` from the formula
below rather than clearing it unconditionally.

This means two instructions with the SAME destination register value
before AND after execution (since both are value no-ops) can leave `C`
in DIFFERENT states, purely depending on whether the count register
held `0` or `32`. Verified directly and proven with a dedicated test
per mnemonic using the identical operand value for both `orig_shift`
values, confirming the destination matches while `C` diverges.

### C formula, re-derived per mnemonic

**ROL**: `C = bit((32 - shift) & 0x1F)` of the ORIGINAL value. For
`shift` in `1..31`, this simplifies to `bit(32 - shift)`, matching the
quick-count form's own formula exactly. For `shift == 0` (i.e.
`orig_shift == 32`), `(32 - 0) & 0x1F = 0`, so `C = bit 0` of the
ORIGINAL value - the bit that would be the "last one rotated out" of a
complete 32-step left rotation.

**ROR**: `C = bit((shift - 1) & 0x1F)` of the ORIGINAL value. For
`shift` in `1..31`, this simplifies to `bit(shift - 1)`, matching the
quick-count form's own formula. For `shift == 0`, `(0 - 1) & 0x1F =
31` (unsigned wraparound), so `C = bit 31` of the ORIGINAL value - the
bit that would be the "last one rotated out" of a complete 32-step
right rotation (the OPPOSITE end from ROL's own bit 0, matching the
two mnemonics' own opposite rotation directions).

### X is NOT TOUCHED AT ALL

Re-confirmed by direct inspection of Musashi's own `rol,32,r`/
`ror,32,r` handlers, neither of which assigns `FLAG_X` anywhere in
either branch - matching ROL's/ROR's own quick-count R0247 finding,
extended unchanged to the register-count form. Proven with the same
two-sided test pair per mnemonic R0247's own quick-count tests
established (X starts clear/rotation sets C -> X stays clear; X starts
set/rotation clears C -> X stays set).

### V is ALWAYS CLEAR

Confirmed via Musashi's own unconditional `FLAG_V = VFLAG_CLEAR` in
both branches of both handlers.

## Unified closed-form implementation

Rather than replicate Musashi's own `orig_shift == 32` vs. other
nonzero values as separate cases inside the "rotate" branch, the
handler implementation collapses to:

```c
effective_shift = orig_shift & 0x1F;
if (effective_shift == 0) {
    result = a;                                 /* value no-op */
    is_carry = <single bit of a>;                /* ROL: bit 0, ROR: bit 31 */
} else {
    result = <rotate a by effective_shift>;
    is_carry = <bit of a at the rotated-out position>;
}
```

guarded by the OUTER `orig_shift == 0` early return (a true no-op that
clears `C` unconditionally and returns before this inner logic is ever
reached).

## Independent verification performed before any handler code was written

A standalone 1152-case numeric cross-check: the closed-form formulas
above compared against an independently-coded reference implementation
that performs a LITERAL one-bit-at-a-time rotation `orig_shift` times
(NOT pre-reduced modulo 32 in the reference itself) - this specific
choice of reference implementation positively CONFIRMS the periodicity
assumption the closed-form formula depends on (that rotating `orig_
shift` times bit-by-bit gives the identical result to rotating
`orig_shift & 31` times), rather than merely assuming it holds. Zero
mismatches across all 64 possible `orig_shift` values (`0` through
`63`), 9 representative 32-bit operand patterns, and both directions.

## Register-field roles, same-register handling: identical to ASL/ASR/LSL/LSR

No new mechanism beyond the CCR-formula re-derivation. The same "read
all inputs before writing any output" discipline (proven for
`ROL.L D3,D3`/`ROR.L D3,D3`) and register-field roles carry over
unchanged.

## No fallible operation

Both forms operate purely on registers - no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, against the quick-count form and against the sibling mnemonic

Confirmed by dedicated regressions: a quick-count-shaped opcode
(bit 5 = 0) still decodes as a quick rotate; ROL's own and ROR's own
real register-count opcodes (differing only in `d`, bit 8) each decode
through their own handler.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0xE1B8`/`0xE0B8` before
writing any code.

## What remains deferred

ROXL's/ROXR's own register-count form (likely yet another distinct
shape given the 33-bit rotation period - its own Gate 0 should
re-derive it fresh, not assume it matches either this Release's own
two-way branch or ASL/ASR/LSL/LSR's own three-way branch). `.B`/`.W`
sizes for the register-count form. Every Memory `<ea>` destination
form.
