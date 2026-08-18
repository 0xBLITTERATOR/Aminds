# CMP.L (xxx).W,Dn — Semantics

## Encoding

```
1011 DDD 010 111 000
```

Ea-mode `111`, register field `000` (Absolute Short). Unlike every
prior CMP mechanism, the register field is overloaded to select a
sub-addressing-mode rather than naming a register, so the MASK widens
to `0xF1FF` (checking the full 3-bit register field), reused from
ADD's own R0075 finding. `MATCH = 0xB0B8`, continuing the established
`+0x08` ea-mode step from R0132's own `0xB0B0` (Indexed).

Followed by one 16-bit extension word holding the absolute address.

## Execution

```
ext_word = Memory16[pc + 2]        (fallible read #1)
address = sign_extend_16(ext_word) (NOT zero-extended: 0x8000 -> 0xFFFF8000)
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; there is no base register to write either
pc += 4
```

## No write direction, X never touched, compute-but-discard

Reused unchanged from R0124's own finding.

## Two fallible operations, first-fail-wins

Reused unchanged from R0130's/R0132's own finding.

## No base register at all

Unlike Address Register Indirect through Indexed, Absolute Short has
no `An` field in its own encoding — the effective address comes
directly from the sign-extended extension word. This is not merely
"A7 not applicable" (as at Indexed's own base role) but a structurally
different mechanism: there is no address register operand to consider
at all.
