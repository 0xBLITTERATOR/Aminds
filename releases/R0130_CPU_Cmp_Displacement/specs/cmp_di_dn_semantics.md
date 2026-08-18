# CMP.L (d16,An),Dn — Semantics

## Encoding

```
1011 DDD 010 101 AAA
```

Same shape as R0124's own `CMP.L (An),Dn`, only the ea-mode field
(bits 5-3) changes: `101` (Displacement) vs `010` (Address Register
Indirect). `AM_CPU_OPCODE_CMP_L_DI_DN_MASK = 0xF1F8`, `MATCH = 0xB0A8`.

## Execution

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend_16(ext_word)
base = An
address = base + displacement
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b                     (computed for flags only)
N/Z/V/C set from result; X NEVER touched
Dn is NEVER written; An is NEVER written
pc += 4
```

## Two fallible operations, first-fail-wins

Reused unchanged from MOVE's own R0037/ADD's own R0069/SUB's own R0099
finding. If the extension-word read fails, nothing else happens. If
the extension word read succeeds but the effective-address read fails,
`pc` is still NOT advanced and no state commits — the extension word
having been read successfully does not partially commit anything.

## No write direction, X never touched, compute-but-discard

All reused unchanged from R0124's own finding.

## No A7 exception

Displacement addressing has no auto-modify side effect at all — no
question of an A7-specific increment/decrement amount arises.

## A7 aliasing (as a base, not an auto-modify target)

`read_address_register` is reused unchanged — `An=A7` correctly
aliases `usp`/`ssp` per privilege mode as the base value, with no side
effect on it.
