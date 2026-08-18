# CMP.B/W (d8,PC,Xn),Dn — Semantics

## Encoding

```
CMP.B (d8,PC,Xn),Dn:  1011 DDD 000 111 011   MASK 0xF1FF, MATCH 0xB03B
CMP.W (d8,PC,Xn),Dn:  1011 DDD 001 111 011   MASK 0xF1FF, MATCH 0xB07B
```

Same shape as R0140's own `CMP.L (d8,PC,Xn),Dn` (`MATCH = 0xB0BB`),
only the opmode field (bits 8-6) changes: `000` (byte, step `-0x80`
from `.L`) / `001` (word, step `-0x40` from `.L`) vs `010` (long).
`MASK = 0xF1FF` unchanged.

Followed by one 16-bit brief extension word, identical shape reused
from R0132's own Indexed finding.

## Execution (byte shown; word identical with 16-bit reads)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
index = (ext_word bit 15 ? An[reg] : Dn[reg])
if index size bit == 0: index = sign_extend_16(index & 0xFFFF)
disp8 = sign_extend_8(ext_word & 0xFF)
base = pc + 2
address = base + index + disp8
b = Memory8[address]               (fallible read #2, byte) / Memory16 (word)
a = D[Dn] & 0xFF (byte) / 0xFFFF (word)
result = a - b                     (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 4
```

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's/R0125's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0140's own finding.

## No base address register at all, but the index role IS applicable

Reused unchanged from R0140's own finding, reconfirmed at each size.
