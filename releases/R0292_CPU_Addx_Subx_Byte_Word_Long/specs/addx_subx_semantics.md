# R0292 — ADDX.B/.W/.L and SUBX.B/.W/.L Semantics

## Encoding

`ADDX.sz Dy,Dx`: `1101 xxx 1 ss 00 0 yyy`, base `0xD100`.
`ADDX.sz -(Ay),-(Ax)`: same shape with bit 3 set, base `0xD108`.
`SUBX.sz Dy,Dx`: `1001 xxx 1 ss 00 0 yyy`, base `0x9100`.
`SUBX.sz -(Ay),-(Ax)`: base `0x9108`.
`+0x40` per size step (byte=00, word=01, long=10) for both.

| Form                  | MASK   | MATCH  |
|-----------------------|--------|--------|
| ADDX.B Dy,Dx          | 0xF1F8 | 0xD100 |
| ADDX.W Dy,Dx          | 0xF1F8 | 0xD140 |
| ADDX.L Dy,Dx          | 0xF1F8 | 0xD180 |
| ADDX.B -(Ay),-(Ax)    | 0xF1F8 | 0xD108 |
| ADDX.W -(Ay),-(Ax)    | 0xF1F8 | 0xD148 |
| ADDX.L -(Ay),-(Ax)    | 0xF1F8 | 0xD188 |
| SUBX.B Dy,Dx          | 0xF1F8 | 0x9100 |
| SUBX.W Dy,Dx          | 0xF1F8 | 0x9140 |
| SUBX.L Dy,Dx          | 0xF1F8 | 0x9180 |
| SUBX.B -(Ay),-(Ax)    | 0xF1F8 | 0x9108 |
| SUBX.W -(Ay),-(Ax)    | 0xF1F8 | 0x9148 |
| SUBX.L -(Ay),-(Ax)    | 0xF1F8 | 0x9188 |

## The R/M Bit Position

Bit 3 (not bit 5) distinguishes the two forms. This matters because
ADD's own memory-destination ("reverse") form (opmode 100/101/110)
uses a full 6-bit `<ea>` field (bits 5-0) that legally includes
predecrement addressing (`mode=100`, e.g. `ADD.B Dn,-(An)`, already
implemented as `AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120`). Had R/M
been placed at bit 5, ADDX's own `-(Ay),-(Ax)` form would have
numerically collided with that real, already-implemented ADD form.
Placing R/M at bit 3 instead means the "mode" bits (5-3) read as `001`
(An-direct) for ADDX's predecrement form — a mode ALWAYS excluded from
ADD's own memory-alterable destination set — so the two genuinely
never overlap.

## Semantics

`Dy,Dx` form: `Dx = Dx + Dy + X` (ADDX) or `Dx = Dx - Dy - X` (SUBX),
narrow-width partial read/write exactly like ADD.B/W Dn,Dn.

`-(Ay),-(Ax)` form: Ay is predecremented and the source operand read
from the new address; Ax is predecremented and the destination
operand read from the new address; the result is computed and written
to Ax's new address; both address registers are committed only after
every fallible step succeeds.

## CCR

Identical shape to ADD's/SUB's own already-proven formula, extended
with the `X` term:

- ADDX: `is_carry = (a + b + X_in) overflows the width`; `is_overflow
  = (~(a^b) & (a^result) & sign_bit) != 0`
- SUBX: `is_borrow = (a - b - X_in) underflows the width`;
  `is_overflow = ((a^b) & (a^result) & sign_bit) != 0`
- Both: `C` = `X` (output) = the carry/borrow bit; `N` unconditionally
  recomputed; `Z` STICKY (reusing `set_negx_nz_flags` verbatim: cleared
  on nonzero, left untouched on zero)

## PC Advancement

`+2` for both forms at every size — neither the register-direct nor
the predecrement addressing mode requires an extension word.
