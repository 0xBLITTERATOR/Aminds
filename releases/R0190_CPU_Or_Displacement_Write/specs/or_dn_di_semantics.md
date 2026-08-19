# OR.L Dn,(d16,An) — Semantics

## Encoding

```
1000 DDD 011 101 AAA + one 16-bit displacement extension word
```

Same shape as OR.L (d16,An),Dn (`MATCH = 0x80A8`), only the opmode
field changes from `010` (read) to `011` (write) — the established
`+0x100` write-opmode step. `AM_CPU_OPCODE_OR_L_DN_DI_MASK = 0xF1F8`,
`MATCH = 0x81A8`.

## Execution

```
ext_word = Memory16[pc + 2]              (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
base = An
address = base + displacement
src = D[Dn]
dst = Memory32[address]                  (fallible operation #2)
result = src | dst
Memory32[address] = result               (fallible operation #3)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## Extension-word-first read-modify-write ordering

Confirmed by direct inspection of AND's own `handle_and_l_dn_di`: the
extension word is read FIRST, the effective address is computed, THEN
the destination is read and written at that same address. THREE
fallible Memory operations — a genuinely new count for OR, different
from every prior mechanism's own two-operation write shape. On ANY
failure, `cpu` is completely unmodified and `pc` is NOT advanced.

## No A7 exception

Displacement addressing has no auto-modifying side effect.

## CCR reused unchanged from OR.L Dn,(An) (R0178)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
