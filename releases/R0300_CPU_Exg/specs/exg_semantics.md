# R0300 — EXG Semantics

## Encoding

`EXG Dx,Dy` / `EXG Ax,Ay` / `EXG Dx,Ay`: `1100 xxx 1 ooooo yyy`, base
shape shared with ABCD's own top nibble (`1100`), MASK `0xF1F8`.

| Form | MASK | MATCH | Opmode (bits 7-3) |
|------|------|-------|---------------------|
| EXG Dx,Dy | 0xF1F8 | 0xC140 | 01000 |
| EXG Ax,Ay | 0xF1F8 | 0xC148 | 01001 |
| EXG Dx,Ay | 0xF1F8 | 0xC188 | 10001 |

## No Adjacency Hazard

In AND's own 3-bit-opmode terms (bits 8-6), all three EXG forms land
on AND's own "reverse" (memory-destination) opmode territory
(`100`/`110`). But EXG's own fixed mode-field bits (bits 5-3) are
always `000` (Dn-direct, for `Dx,Dy`/`Dx,Ay`) or `001` (An-direct, for
`Ax,Ay`) — BOTH permanently excluded from AND's own memory-alterable
destination set. This is the third time this exact bit-field argument
has resolved a potential collision in this codebase (after ADDX/ADD,
R0292, and ABCD/AND, R0293).

## Semantics

```
EXG Dx,Dy: temp = Dx; Dx = Dy; Dy = temp
EXG Ax,Ay: temp = Ax; Ax = Ay; Ay = temp   (via read/write_address_register)
EXG Dx,Ay: temp = Dx; Dx = Ay; Ay = temp   (Ay via read/write_address_register)
```

`Ax,Ay` and `Dx,Ay` both use `read_address_register`/`write_address_
register` for their own An-side operand, correctly resolving the
`reg==7` current-mode alias (`usp` in User mode, `ssp` in Supervisor
mode) in either direction.

`Dx,Ay` is the ONLY MC68000 instruction that ever moves a full 32-bit
value directly between a data register and an address register
without any addressing-mode computation.

## CCR

**No flags are affected at all** — not `X`, not `N`, not `Z`, not `V`,
not `C`. This is stronger than every prior "unaffected" instance in
this codebase (CLR/NOT's own X; TAS's own X): EXG genuinely does not
touch the CCR byte in any way.

## PC Advancement

`+2` for every form — no extension words exist for EXG at all.

## Fallibility

None. Every operand access is a direct register read/write (via
`cpu->d[]` or the already-proven `read_address_register`/`write_
address_register` accessors), with no Memory access anywhere in
execution. This is the second instruction in this project's own
history (after LEA's own AI form, R0241) where a successful decode is
GUARANTEED never to fail.
