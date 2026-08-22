# R0291 — NEGX.B/.W/.L Semantics

## Encoding

`NEGX.sz <ea>`: `0100 0000 ss mmmrrr`, where `ss` = `00` (byte), `01`
(word), `10` (long); `mmmrrr` selects the addressing mode/register
exactly as CLR/NEG/NOT already do. Base `0x4000`, `+0x40` per size,
`+0x10` per addressing mode (`+0x08` for AI, doubling per step exactly
as the sibling family).

| Form              | MASK     | MATCH    |
|-------------------|----------|----------|
| NEGX.B Dn         | 0xFFF8   | 0x4000   |
| NEGX.W Dn         | 0xFFF8   | 0x4040   |
| NEGX.L Dn         | 0xFFF8   | 0x4080   |
| NEGX.B (An)       | 0xFFF8   | 0x4010   |
| NEGX.B (An)+      | 0xFFF8   | 0x4018   |
| NEGX.B -(An)      | 0xFFF8   | 0x4020   |
| NEGX.B (d16,An)   | 0xFFF8   | 0x4028   |
| NEGX.B (d8,An,Xn) | 0xFFF8   | 0x4030   |
| NEGX.B (xxx).W    | 0xFFFF   | 0x4038   |
| NEGX.B (xxx).L    | 0xFFFF   | 0x4039   |
| NEGX.W ...        | (same ladder, +0x40 base = 0x4050-0x4079)      |
| NEGX.L ...        | (same ladder, +0x40 base = 0x4090-0x40B9)      |

`0x40C0`-`0x40FF` (size field `11`) already belongs to `MOVE SR,<ea>`
(R0286) — confirmed by direct inspection, not a new collision this
Release introduces.

## Semantics

For each width, `result = 0 - operand - X` (mod 2^width), where `X`
is the incoming X flag (0 or 1), read BEFORE the computation and
consumed as a genuine input.

## CCR

- `is_borrow = (operand != 0) || (X_in != 0)` — false ONLY when both
  are zero
- `is_overflow = (operand & result & sign_bit) != 0` — the identical
  NEG-shaped formula, applied to the X-adjusted result
- `C` = `is_borrow`
- `X` (output) = `is_borrow` (same as C)
- `N` = result's own sign bit, unconditionally recomputed
- `Z` = **STICKY**: cleared if `result != 0`; left completely
  UNCHANGED if `result == 0` (never forced to 1)

## Non-Obvious Property: No Overflow When X=1

For any width `n`, when `X_in = 1` and `operand` has its own sign bit
set (a negative-signed value in `[2^(n-1), 2^n - 1]`):

```
result = (2^n - operand - 1) mod 2^n = (2^n - 1 - operand)
```

Since `operand >= 2^(n-1)`, `result <= 2^n - 1 - 2^(n-1) = 2^(n-1) - 1`
— always strictly below `2^(n-1)`, so `result`'s own sign bit is
always 0. Therefore `operand & result & sign_bit` can never be
nonzero when `X_in = 1`: overflow genuinely cannot occur in this case,
for any width. Confirmed by direct test against the width's own
most-negative operand value with `X=1`.

## PC Advancement

Identical to CLR/NEG/NOT at every addressing mode: `+2` for Dn/(An)/
(An)+/-(An), `+4` for (d16,An)/(d8,An,Xn)/(xxx).W, `+6` for (xxx).L.

## Why Z Is Sticky

A software extended-precision negation processes several words in
sequence (typically low word to high word, chaining X as the borrow).
Each word must independently determine "is THIS word's own result
zero" (via C/X/N), but the OVERALL multi-word Z flag must only ever be
CLEARED by a nonzero word, never SET by a zero one — otherwise a zero
high word would incorrectly erase an earlier nonzero low word's own
finding and falsely report the entire multi-word value as zero.
