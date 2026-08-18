# CMP.L (d8,An,Xn),Dn — Semantics

## Encoding

```
1011 DDD 010 110 AAA
```

Same shape as R0130's own `CMP.L (d16,An),Dn`, only the ea-mode field
(bits 5-3) changes: `110` (Indexed) vs `101` (Displacement).
`AM_CPU_OPCODE_CMP_L_IX_DN_MASK = 0xF1F8`, `MATCH = 0xB0B0`.

Followed by one 16-bit brief extension word:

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
base = An
address = base + index + disp8
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; base An is NEVER written
pc += 4
```

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's own finding.

## A7 aliasing: two independent roles

`read_address_register` is used for both the base role and, when the
index type bit selects it, the index role. Both are re-confirmed
independently via dedicated tests — A7 correctly aliases usp/ssp per
privilege mode in EITHER role, and the two roles are not assumed
symmetric just because they share the same underlying accessor
function.
