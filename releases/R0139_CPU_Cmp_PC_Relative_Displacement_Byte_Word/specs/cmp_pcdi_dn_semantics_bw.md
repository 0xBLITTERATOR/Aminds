# CMP.B/W (d16,PC),Dn — Semantics

## Encoding

```
CMP.B (d16,PC),Dn:  1011 DDD 000 111 010   MASK 0xF1FF, MATCH 0xB03A
CMP.W (d16,PC),Dn:  1011 DDD 001 111 010   MASK 0xF1FF, MATCH 0xB07A
```

Same shape as R0138's own `CMP.L (d16,PC),Dn` (`MATCH = 0xB0BA`), only
the opmode field (bits 8-6) changes: `000` (byte, step `-0x80` from
`.L`) / `001` (word, step `-0x40` from `.L`) vs `010` (long). `MASK =
0xF1FF` unchanged.

Followed by one 16-bit sign-extended displacement extension word.

## Execution (byte shown; word identical with 16-bit reads)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend_16(ext_word)
base = pc + 2                      (the address of the extension word itself)
address = base + displacement
b = Memory8[address]               (fallible read #2, byte) / Memory16 (word)
a = D[Dn] & 0xFF (byte) / 0xFFFF (word)
result = a - b                     (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 4
```

## pc+2 base, reconfirmed at each size

Reused unchanged from R0138's own finding. Proven independently at
each size via the same self-overlapping zero-displacement test
technique.

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's/R0125's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0138's own finding.

## No base address register at all

Reused unchanged from R0138's own finding.
