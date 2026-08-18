# CMP.B/W (d8,An,Xn),Dn — Semantics

## Encoding

```
CMP.B (d8,An,Xn),Dn:  1011 DDD 000 110 AAA   MASK 0xF1F8, MATCH 0xB030
CMP.W (d8,An,Xn),Dn:  1011 DDD 001 110 AAA   MASK 0xF1F8, MATCH 0xB070
```

Same shape as R0132's own `CMP.L (d8,An,Xn),Dn` (`MATCH = 0xB0B0`),
only the opmode field (bits 8-6) changes: `000` (byte, step `-0x80`
from `.L`) / `001` (word, step `-0x40` from `.L`) vs `010` (long).

Followed by one 16-bit brief extension word, identical shape reused
from R0132:

```
bit 15    : index type (0 = Dn, 1 = An)
bits 14-12: index register number
bit 11    : index size (0 = word, sign-extended; 1 = long)
bits 7-0  : signed 8-bit displacement
```

## Execution (byte shown; word identical with 16-bit reads)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
index = (ext_word bit 15 ? An[reg] : Dn[reg])
if index size bit == 0: index = sign_extend_16(index & 0xFFFF)
disp8 = sign_extend_8(ext_word & 0xFF)
base = An
address = base + index + disp8
b = Memory8[address]               (fallible read #2, byte) / Memory16 (word)
a = D[Dn] & 0xFF (byte) / 0xFFFF (word)
result = a - b                     (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written; base An is NEVER written
pc += 4
```

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's/R0125's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0132's own finding.

## A7 aliasing: index role only

The base has no auto-modify side effect (Indexed is not an auto-modify
mechanism), so A7-as-base is not a distinguishing case beyond ordinary
register read. A7-as-INDEX is re-confirmed independently at each size
via a dedicated test, reusing R0132's own finding that the index role
correctly aliases usp/ssp per privilege mode.
