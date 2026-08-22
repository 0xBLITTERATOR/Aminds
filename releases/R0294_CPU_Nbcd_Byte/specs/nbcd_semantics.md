# R0294 — NBCD Semantics

## Encoding

`NBCD <ea>`: `0100 1000 00 mmmrrr`, base `0x4800`. No size field
(always byte). Occupies the opmode `00` slot in the same `0100 1000
oo mmmrrr` row SWAP (`01`) and EXT.W/EXT.L (`10`/`11`) already share.

| Form         | MASK   | MATCH  |
|--------------|--------|--------|
| NBCD Dn      | 0xFFF8 | 0x4800 |
| NBCD (An)    | 0xFFF8 | 0x4810 |
| NBCD (An)+   | 0xFFF8 | 0x4818 |
| NBCD -(An)   | 0xFFF8 | 0x4820 |
| NBCD (d16,An)| 0xFFF8 | 0x4828 |
| NBCD (d8,An,Xn) | 0xFFF8 | 0x4830 |
| NBCD (xxx).W | 0xFFFF | 0x4838 |
| NBCD (xxx).L | 0xFFFF | 0x4839 |

## Semantics

`result = 0 -BCD operand -BCD X`, R0293's own SBCD algorithm with the
minuend fixed at 0:

```
ll = 0 - (operand & 0xF) - X
hh = 0 - (operand >> 4)
if (ll < 0) { ll += 10; hh -= 1 }
if (hh < 0) { hh += 10; borrow = 1 } else { borrow = 0 }
result = (hh << 4) | ll
```

## Hand-Verified Worked Examples

| operand | X | Expected (decimal) | Result | Borrow |
|---------|---|---------------------|--------|--------|
| 0x00 | 0 | 0-0=0 (true no-op) | 0x00 | 0 |
| 0x01 | 0 | 0-1=-1 (wraps) | 0x99 | 1 |
| 0x99 | 0 | 0-99=-99 (wraps) | 0x01 | 1 |
| 0x50 | 1 | 0-50-1=-51 (wraps) | 0x49 | 1 |
| 0x42 | 0 | 0-42=-42 (wraps) | 0x58 | 1 |

## CCR

Identical resolution to ABCD/SBCD (R0293):

- `X` (output) = the decimal borrow bit
- `Z` = STICKY (reuses `set_negx_nz_flags`: cleared if the result is
  nonzero, left completely UNCHANGED if the result is zero)
- `C` = the decimal borrow bit
- `N` = computed from the result's own sign bit (this codebase's own
  documented resolution of the Motorola manual's "Undefined" status)
- `V` = unconditionally CLEARED (this codebase's own documented
  resolution of the same "Undefined" status)

## PC Advancement

Identical to CLR/NEG/NOT/NEGX at every addressing mode: `+2` for
Dn/(An)/(An)+/-(An), `+4` for (d16,An)/(d8,An,Xn)/(xxx).W, `+6` for
(xxx).L.

## Canary-Opcode Correction

NBCD's own opcode (`0x4800`) served as the "legally-defined-but-
undecoded" canary value in `test_cpu_instruction_cycle.c` and
`test_cpu_exception.c` since R0280 (when TRAP #0 was made real,
displacing the previous canary). Both files are corrected in this
Release to use `TAS.B Dn` (`0x4AC0`) instead - confirmed still
genuinely unimplemented by direct inspection of `AM_CPU_OPCODE_TST_*`'s
own doc comment (already documenting TAS's own untouched
`0x4AC0`-`0x4AFF` range) and a proactive grep across the entire
codebase.
