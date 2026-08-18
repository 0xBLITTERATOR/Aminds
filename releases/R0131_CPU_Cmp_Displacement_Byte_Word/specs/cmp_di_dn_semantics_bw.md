# CMP.B/W (d16,An),Dn — Semantics

## Encoding

```
1011 DDD 000 101 AAA   (byte)
1011 DDD 001 101 AAA   (word)
```

Same shape as R0130's own `CMP.L (d16,An),Dn`, only the opmode field
(bits 8-6) changes: `000`=byte, `001`=word (vs `010`=long, R0130).
Ea-mode stays `101` (Displacement).

`AM_CPU_OPCODE_CMP_B_DI_DN_MASK = 0xF1F8`, `MATCH = 0xB028`.
`AM_CPU_OPCODE_CMP_W_DI_DN_MASK = 0xF1F8`, `MATCH = 0xB068`.

## Execution

```
ext_word = Memory16[pc + 2]              (fallible read #1)
displacement = sign_extend_16(ext_word)
address = An + displacement
b = Memory8/16[address]                  (fallible read #2)
a = D[Dn] & size-mask
result = a - b                           (computed for flags only)
N/Z/V/C set from result at the narrow width; X NEVER touched
Dn is NEVER written; An is NEVER written
pc += 4
```

## No write direction, X never touched, compute-but-discard

All reused unchanged from R0124's/R0130's own findings.

## Two fallible operations, first-fail-wins, at either size

Reused unchanged from R0130's own finding, re-confirmed at byte/word
width.

## No A7 exception

Displacement addressing has no auto-modify side effect at all.
