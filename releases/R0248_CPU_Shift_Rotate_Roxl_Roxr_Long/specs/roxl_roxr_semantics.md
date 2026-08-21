# Technical Specification — ROXL/ROXR #<data>,Dn Semantics
Release: R0248_CPU_Shift_Rotate_Roxl_Roxr_Long

## Objective
Derive `ROXL`/`ROXR #<data>,Dn`'s encoding and CCR effects precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience"), for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Encoding

```
ROXL.L #<data>,Dn: 1110 ccc 1 10 0 10 rrr
ROXR.L #<data>,Dn: 1110 ccc 0 10 0 10 rrr
```

Identical to ASL/ASR/LSL/LSR's own R0245/R0246 shape and ROL/ROR's own
R0247 shape except `tt` (bits 4-3) = `10` (Rotate through Extend)
instead of `00`/`01`/`11`.

`AM_CPU_OPCODE_ROXL_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROXL_L_DN_MATCH = 0xE190` (the quick-count field
wildcarded to `0`).
`AM_CPU_OPCODE_ROXR_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROXR_L_DN_MATCH = 0xE090`.

Cross-checked against the well-known real-hardware opcode value with
the quick-count field explicitly ORed in at 1: `ROXL.L #1,D0 =
(0xE190 | (1 << 9)) = 0xE390` — matches. This value, and the `tt`
field ordering it confirms (`00`=AS, `01`=LS, `10`=ROX, `11`=RO), was
already independently cross-checked by R0247's own derivation before
ROXL/ROXR were in this project's scope at all — R0248 consumes that
pre-validated ordering directly rather than re-deriving it from
scratch.

## Applying R0245's own lesson proactively, a fourth time

Both MATCH constants were derived correctly as their own field=0 base
from the start (not the field=1 cross-check value), verified by direct
arithmetic before any handler code was written — the fourth
consecutive Shift/Rotate Release to apply this discipline correctly.

## GENUINELY NEW: a third distinct CCR relationship for this family

Three mnemonic families in this Shift/Rotate group now demonstrate
three different relationships between `X` and the rest of the CCR:

1. **Shift (ASL/ASR/LSL/LSR, R0245/R0246):** `X = C`, both freshly
   computed from the operation. `X` is purely an OUTPUT.
2. **Plain Rotate (ROL/ROR, R0247):** `X` is never touched at all —
   neither an input nor an output.
3. **Rotate through Extend (ROXL/ROXR, R0248 — this Release):** `X` is
   BOTH an input AND an output. The OLD value of `X` rotates INTO the
   result at the bit position vacated by the rotation (bit 0 for
   ROXL's left rotation, bit 31 for ROXR's right rotation), and the
   NEW `C` and `X` are then BOTH set together to the value of the bit
   rotated out at the opposite end. This is effectively a 33-bit
   rotation (32 data bits plus `X`), not a 32-bit one.

Re-confirmed by direct inspection of Musashi's own `roxl,32,s`/
`roxr,32,s` handlers: both explicitly read the incoming `XFLAG_AS_1`
value into the rotation and explicitly assign the outgoing
`new_x_flag` to both `FLAG_X` and `FLAG_C` together.

## V is ALWAYS CLEAR

Confirmed via Musashi's own `FLAG_V = VFLAG_CLEAR` in both `roxl,32,s`
and `roxr,32,s`.

## New C / new X — the bit rotated out

- **ROXL's own new `C`/`X`**: bit `(32 - data)` of the ORIGINAL value
  (the bit rotated out of the top) — the SAME bit position ASL's/
  LSL's/ROL's own `C` uses.
- **ROXR's own new `C`/`X`**: bit `(data - 1)` of the ORIGINAL value
  (the bit rotated out of the bottom) — the SAME bit position ASR's/
  LSR's/ROR's own `C` uses.

Independently re-confirmed against Musashi's own `new_x_flag`
expressions in both handlers, not assumed to transfer merely because
the bit position matches the prior mnemonics.

## The rotation itself — derived by hand-simulating the single-bit step

No prior mnemonic in this project has `X` participating as both an
input and an output, so the 32-bit result formula required a fresh
derivation rather than reuse of ROL's/ROR's own formulas.

The single-bit "rotate through X" operation was simulated iterated
`data` times (`data` in `1..8`) to arrive at closed-form bit-position
formulas:

```
ROXL(a, x0, data):
    lower_value = (x0 << (data - 1)) | ((a >> (32 - data)) >> 1)
    result      = (a << data) | lower_value
    new_x       = bit (32 - data) of a

ROXR(a, x0, data):
    upper_value = ((a & ((1 << (data - 1)) - 1)) << 1) | x0
    result      = (a >> data) | (upper_value << (32 - data))
    new_x       = bit (data - 1) of a
```

Safe for `data` in `1..8` — never `0` or `32`, avoiding any shift-
amount UB (a right-operand of 0 or ≥ the type's own bit width is
undefined behavior in C for the shift operators). Both formulas
avoid ever shifting by 32 or by a negative amount for any `data` in
this range.

## Independent verification performed before any handler code was written

1. **Musashi cross-check**: read `roxl,32,s`/`roxr,32,s` in full,
   focusing on the non-64-bit fallback branch for a clearer bit-by-bit
   derivation than the 64-bit-rotate fast path.
2. **Hand trace**: `a = 1, x0 = 1, data = 1` → expected `new_x = 0,
   result = 3`, confirmed via an independent 64-bit-rotate cross-check
   method (treat `a` and `x0` as a 33-bit value packed into a 64-bit
   word, rotate, unpack) — matched the closed-form formula above.
3. **Standalone 256-case numeric cross-check**: a scratch host program
   compared the closed-form formulas above against an iterative
   single-bit reference implementation (the literal "rotate through X
   one bit at a time, `data` times" loop) across all 8 quick-counts ×
   both starting `X` values × 8 representative 32-bit operand patterns
   (`0x00000001`, `0x80000000`, `0xFFFFFFFF`, `0x12345678`,
   `0xAAAAAAAA`, `0x55555555`, `0x00000000`, `0xFFFFFFFE`), for both
   ROXL and ROXR. Zero mismatches across all 256 checks — this
   specifically resolves the one formula (ROXR) that lacked a fully
   independent hand-verified numeric trace, since a full hex-arithmetic
   64-bit cross-check for ROXR proved error-prone to perform reliably
   by hand.

## No fallible operation

Both forms operate purely on registers — no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, both within the pair and against ROL/ROR

Confirmed by dedicated regressions: ROXL's own sibling ROXR opcode
(and vice versa) still decodes through its own handler; ROL's/ROR's
own real opcodes (differing only in `tt`) still decode through THEIR
OWN handlers when presented to a test built around ROXL's/ROXR's own
MASK/MATCH constants — confirming they are not misdecoded as ROX's own
rotate-through-X effect.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values before writing any code.

## What remains deferred

`.B`/`.W` sizes; the register-count form; every Memory `<ea>`
destination form. The quick-count, `.L`-size, Dn-destination
Shift/Rotate family (ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR) is now 100%
complete.
