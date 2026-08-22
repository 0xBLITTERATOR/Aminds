# R0290 — NEG.B/.W/.L Semantics

## Encoding

`NEG.sz <ea>`: `0100 0100 ss mmmrrr`, where `ss` = `00` (byte), `01`
(word), `10` (long); `mmmrrr` selects the addressing mode/register
exactly as CLR/NOT already do. Derived by direct bit-position
cross-check against `AM_CPU_OPCODE_CLR_B_MASK`/`MATCH` (`0x4200`) and
`AM_CPU_OPCODE_NOT_B_MASK`/`MATCH` (`0x4600`) — same `0100 0dd0`
family shape, `dd` = `00`(NEGX)/`01`(CLR)/`10`(NEG)/`11`(NOT).

| Form              | MASK     | MATCH    |
|-------------------|----------|----------|
| NEG.B Dn          | 0xFFF8   | 0x4400   |
| NEG.W Dn          | 0xFFF8   | 0x4440   |
| NEG.L Dn          | 0xFFF8   | 0x4480   |
| NEG.B (An)        | 0xFFF8   | 0x4410   |
| NEG.B (An)+       | 0xFFF8   | 0x4418   |
| NEG.B -(An)       | 0xFFF8   | 0x4420   |
| NEG.B (d16,An)    | 0xFFF8   | 0x4428   |
| NEG.B (d8,An,Xn)  | 0xFFF8   | 0x4430   |
| NEG.B (xxx).W     | 0xFFFF   | 0x4438   |
| NEG.B (xxx).L     | 0xFFFF   | 0x4439   |
| NEG.W ...         | (same ladder, +0x40 base = 0x4450-0x4479)      |
| NEG.L ...         | (same ladder, +0x40 base = 0x4490-0x44B9)      |

`0x44C0`-`0x44FF` (size field `11`) is already claimed by `MOVE
<ea>,CCR` (R0284) — confirmed by direct inspection, not a new
collision this Release introduces.

## Semantics

For each width, `result = 0 - operand` (mod 2^width), computed and
written back exactly where CLR/NOT already write: Dn's own low
byte/word/full register for register-direct, a genuine read-modify-
write for all seven memory forms.

## CCR

Reuses SUB's own already-proven formula (R0011/R0014) with the
minuend fixed at 0:

- `N` = result's own sign bit
- `Z` = result == 0
- `V` = `(operand & result & sign_bit) != 0` — true only when
  `operand` is the width's own most-negative value (`0x80`/`0x8000`/
  `0x80000000`), since that value's negation cannot be represented
- `C` = `operand != 0` — any nonzero operand always borrows from a
  fixed zero minuend; only `operand == 0` produces `C = 0`
- `X` = set identically to `C` (Motorola manual: "X: Set to the value
  of C")

## PC Advancement

Identical to CLR/NOT at every addressing mode: `+2` for Dn/(An)/
(An)+/-(An), `+4` for (d16,An)/(d8,An,Xn)/(xxx).W, `+6` for (xxx).L.

## Boundary Reference

- operand=0: result=0, V=0, C=0, X=0, Z=1, N=0 (the only true no-op)
- operand=1 (or any small positive value): V=0, C=1, X=1, N=1, Z=0
- operand=most-negative value: result=operand (wraps to itself), V=1,
  C=1, X=1, N=1, Z=0
- ordinary mid-range operand: V=0, C=1, X=1, sign of result is the
  opposite of operand's own sign
