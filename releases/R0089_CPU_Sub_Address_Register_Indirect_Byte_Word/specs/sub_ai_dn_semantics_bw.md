# SUB.B/W (An),Dn — Semantics

## Encoding

```
SUB.B (An),Dn: 1001 DDD 000 010 AAA
SUB.W (An),Dn: 1001 DDD 001 010 AAA
```

Same shape as R0087's own `.L` form, only the opmode field (bits 8-6)
changes: `000` (byte), `001` (word), versus `.L`'s own `010`.

`AM_CPU_OPCODE_SUB_B_AI_DN_MASK = 0xF1F8`, `MATCH = 0x9010`.
`AM_CPU_OPCODE_SUB_W_AI_DN_MASK = 0xF1F8`, `MATCH = 0x9050`.

## Execution

```
a = D[Dn] (narrowed to the operand's own size)
b = Memory[An] (narrow read: 8 or 16 bits)
result = a - b (narrow-width subtraction)
D[Dn] = (D[Dn] with its own low byte/word replaced by result)
N/Z/V/C/X computed at the narrow width, same formula as SUB.B/W Dn,Dn
    (R0014)
pc += 2
```

Confirmed via the cached Musashi source
(`M68KMAKE_OP(sub, 8, er, .)` / `sub, 16, er, .`): the fetched value
is read via a genuine narrow read at the effective address, not a
wider read masked down.

## Failure mode

The single fallible operation, at each size, is the narrow Memory
read at the address held in `An`. On failure, `cpu` is left completely
unchanged.

## Register aliasing

`An` may be A7; `read_address_register` resolves A7 to `usp` in user
mode and `ssp` in supervisor mode, unchanged from every prior reuse of
this helper.
