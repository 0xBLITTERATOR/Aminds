# SUB.L (An)+,Dn — Semantics

## Encoding

```
1001 DDD 010 011 AAA
```

Same shape as R0087's own plain-indirect form, only the effective-
address mode field (bits 5-3) changes: `011` (Postincrement), versus
`010` (plain indirect, R0087).

`AM_CPU_OPCODE_SUB_L_PI_DN_MASK = 0xF1F8`, `MATCH = 0x9098`.

## Execution

```
address = An (the CURRENT value, before any modification)
b = Memory[address]
An = address + 4   (only after a successful read)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 2
```

Reuses MOVE's own R0029 Postincrement address-computation machinery
(`read_address_register`/`write_address_register`) completely
unchanged — the increment always happens AFTER the read, and only if
the read succeeded.

## Failure mode

The single fallible operation is the source read at the CURRENT
address. On failure, `An` is NOT incremented and `cpu` is left
completely unchanged.

## A7 byte-size exception

Not yet relevant at `.L` size — MOVE's own R0031 finding (A7 always
increments by 2 for a byte-sized postincrement, never by 1) applies
only to a byte-sized wave. Deferred explicitly to SUB's own eventual
byte/word Postincrement Release.

## No write direction (out of this Release's own scope)

`SUB.L Dn,(An)+` does not exist on real MC68000 hardware —
Postincrement is never a legal register-to-effective-address
destination the same way plain indirect is. This fact is inherited
from MOVE's/ADD's own established addressing-mode catalogue and is
not re-derived fresh in this Release, since it concerns SUB's own
future scope, not this Release's own read-direction implementation.
