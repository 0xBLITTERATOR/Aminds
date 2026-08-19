# OR.L (d8,An,Xn),Dn — Semantics

## Encoding

```
1000 DDD 010 110 AAA
```

Same shape as OR.L (An),Dn (`MATCH = 0x8090`), only the ea-mode field
(bits 5-3) changes from `010` (Address Register Indirect) to `110`
(Indexed) — the `+0x20` ea-mode step. `AM_CPU_OPCODE_OR_L_IX_DN_MASK =
0xF1F8`, `MATCH = 0x80B0`.

## Brief extension word format

Reused unchanged from MOVE's own R0041/ADD's own R0072/SUB's own
R0105/CMP's own R0132/AND's own R0160 finding:

```
bit 15    : index register type (0 = Dn, 1 = An)
bits 14-12: index register number
bit 11    : index size (0 = word, sign-extended to 32 bits; 1 = long)
bits 7-0  : 8-bit signed displacement
```

## Execution

```
ext_word = Memory16[pc+2]           (fallible operation #1)
index_value = (index is An) ? An : Dn
if index size == word: index_value = sign_extend_16_to_32(index_value)
base = An (the base role, from bits 2-0 of the opcode word)
address = base + index_value + sign_extend_8_to_32(disp8)
b = Memory32[address]               (fallible operation #2)
a = D[Dn]
result = a | b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## A7 aliasing

NOT APPLICABLE to the base role (no auto-modify side effect at
Indexed, same as Displacement). APPLICABLE to the index role — A7
correctly aliases to usp/ssp per privilege mode when used as the index
register, re-confirmed independently for OR.

## CCR reused unchanged from OR.L (An),Dn (R0177)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
