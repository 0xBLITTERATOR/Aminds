# CMP.L (d8,PC,Xn),Dn — Semantics

## Encoding

```
1011 DDD 010 111 011
```

Ea-mode `111`, register field `011` (PC-relative Indexed) — one more
than PC-relative Displacement's own register field `010`. `MASK =
0xF1FF` (unchanged from PC-relative Displacement). `MATCH = 0xB0BB`
(one more than R0138's own `0xB0BA`).

Followed by one 16-bit brief extension word, identical shape reused
from R0132's own Indexed finding:

```
bit 15    : index type (0 = Dn, 1 = An)
bits 14-12: index register number
bit 11    : index size (0 = word, sign-extended; 1 = long)
bits 7-0  : signed 8-bit displacement
```

## Execution

```
ext_word = Memory16[pc + 2]        (fallible read #1)
index = (ext_word bit 15 ? An[reg] : Dn[reg])
if index size bit == 0: index = sign_extend_16(index & 0xFFFF)
disp8 = sign_extend_8(ext_word & 0xFF)
base = pc + 2                      (PC-relative base = the extension word's own address)
address = base + index + disp8
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 4
```

## Combines two previously-separate machinery pieces

The brief-extension-word index-decode formula is reused unchanged from
Indexed's own R0132 finding. The `pc+2` base is reused unchanged from
PC-relative Displacement's own R0138 finding. Neither piece is new;
their combination at this one mechanism is (confirmed by direct
inspection of ADD's own `handle_add_l_pcix_dn`).

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0132's/R0138's own finding.

## No base address register at all, but the index role IS applicable

PC is not a general-purpose address register, so there is no base-role
A7-aliasing question at all (unlike Indexed's own base role, which was
merely "not applicable"). The INDEX role, however, IS a genuine `An`/
`Dn` register and A7 aliasing is re-confirmed independently in both
privilege modes, reused from R0132's own finding.
