# CMP.B/W (xxx).L,Dn — Semantics

## Encoding

```
CMP.B (xxx).L,Dn:  1011 DDD 000 111 001   MASK 0xF1FF, MATCH 0xB039
CMP.W (xxx).L,Dn:  1011 DDD 001 111 001   MASK 0xF1FF, MATCH 0xB079
```

Same shape as R0136's own `CMP.L (xxx).L,Dn` (`MATCH = 0xB0B9`), only
the opmode field (bits 8-6) changes: `000` (byte, step `-0x80` from
`.L`) / `001` (word, step `-0x40` from `.L`) vs `010` (long). `MASK =
0xF1FF` unchanged.

Followed by one 32-bit extension word holding the absolute address
directly.

## Execution (byte shown; word identical with 16-bit reads)

```
address = Memory32[pc + 2]         (fallible read #1 - the FULL address, no sign-extension)
b = Memory8[address]               (fallible read #2, byte) / Memory16 (word)
a = D[Dn] & 0xFF (byte) / 0xFFFF (word)
result = a - b                     (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 6
```

## No sign-extension at all

Reused unchanged from R0136's own finding, reconfirmed at each size.

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's/R0125's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0136's own finding.

## No base register at all

Reused unchanged from R0134's own finding.
