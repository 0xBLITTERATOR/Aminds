# R0293 — ABCD and SBCD Semantics

## Encoding

`ABCD Dy,Dx`: `1100 xxx 1 0000 0 yyy`, base `0xC100`.
`ABCD -(Ay),-(Ax)`: bit 3 set, base `0xC108`.
`SBCD Dy,Dx`: `1000 xxx 1 0000 0 yyy`, base `0x8100`.
`SBCD -(Ay),-(Ax)`: bit 3 set, base `0x8108`.
No size field — BCD arithmetic is always byte-sized.

| Form               | MASK   | MATCH  |
|--------------------|--------|--------|
| ABCD Dy,Dx         | 0xF1F8 | 0xC100 |
| ABCD -(Ay),-(Ax)   | 0xF1F8 | 0xC108 |
| SBCD Dy,Dx         | 0xF1F8 | 0x8100 |
| SBCD -(Ay),-(Ax)   | 0xF1F8 | 0x8108 |

## Decimal-Correction Algorithm

**ABCD** (`result = a +BCD b +BCD X`):
```
ll = (a & 0xF) + (b & 0xF) + X
if (ll > 9) { ll -= 10; hh_carry = 1 } else { hh_carry = 0 }
hh = (a >> 4) + (b >> 4) + hh_carry
if (hh > 9) { hh -= 10; carry = 1 } else { carry = 0 }
result = (hh << 4) | ll
```

**SBCD** (`result = a -BCD b -BCD X`):
```
ll = (a & 0xF) - (b & 0xF) - X
if (ll < 0) { ll += 10; hh_borrow = 1 } else { hh_borrow = 0 }
hh = (a >> 4) - (b >> 4) - hh_borrow
if (hh < 0) { hh += 10; borrow = 1 } else { borrow = 0 }
result = (hh << 4) | ll
```

### Hand-Verified Worked Examples

| Operation | a | b | X | Expected (decimal) | Result | Carry/Borrow |
|-----------|---|---|---|---------------------|--------|---------------|
| ABCD | 0x15 | 0x27 | 0 | 15+27=42 | 0x42 | 0 |
| ABCD | 0x08 | 0x07 | 0 | 8+7=15 (low-nibble correction) | 0x15 | 0 |
| ABCD | 0x99 | 0x01 | 0 | 99+1=100 (wraps) | 0x00 | 1 |
| ABCD | 0x15 | 0x27 | 1 | 15+27+1=43 | 0x43 | 0 |
| SBCD | 0x42 | 0x27 | 0 | 42-27=15 | 0x15 | 0 |
| SBCD | 0x20 | 0x01 | 0 | 20-1=19 (low-nibble borrow) | 0x19 | 0 |
| SBCD | 0x10 | 0x11 | 0 | 10-11=-1 (wraps) | 0x99 | 1 |
| SBCD | 0x42 | 0x27 | 1 | 42-27-1=14 | 0x14 | 0 |

Each traced by hand before being trusted, using integer decimal
arithmetic on the two packed nibbles independently, then cross-checked
against the algorithm's own computed output.

## CCR

- `X` (output) = the carry/borrow bit (identical to `C`)
- `Z` = STICKY (reuses R0291's own `set_negx_nz_flags`: cleared if the
  result is nonzero, left completely UNCHANGED if the result is zero)
- `C` = the decimal carry (ABCD) or borrow (SBCD) bit
- `N` and `V`: **architecturally "Undefined" per the Motorola manual**
  — this codebase's own deterministic resolution: `N` is computed from
  the result's own sign bit (via `set_negx_nz_flags`, the same rule
  every other flag-setting instruction uses); `V` is unconditionally
  CLEARED. Neither claims to replicate real, unspecified silicon
  behavior — both are explicit, documented engineering choices made
  because no primary-source-confirmed formula exists for either field.

## PC Advancement

`+2` for both forms — neither addressing mode requires an extension
word.

## Full-Atomicity Register Commit (Predecrement Forms)

Identical discipline to R0292's own ADDX/SUBX: both address registers
are committed only after every fallible step (both reads AND the
write) has succeeded.
