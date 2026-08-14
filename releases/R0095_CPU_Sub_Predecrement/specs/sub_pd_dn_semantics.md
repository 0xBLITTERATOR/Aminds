# SUB.L -(An),Dn — Semantics

## Encoding

```
1001 DDD 010 100 AAA
```

Same shape as R0087's own plain-indirect form, only the effective-
address mode field (bits 5-3) changes: `100` (Predecrement), versus
`010` (plain indirect, R0087).

`AM_CPU_OPCODE_SUB_L_PD_DN_MASK = 0xF1F8`, `MATCH = 0x90A0`.

## Execution — decrement before access

```
new_address = An - 4   (computed first, into a local variable)
b = Memory[new_address]
An = new_address   (only after a successful read)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 2
```

Reuses MOVE's own R0033 Predecrement address-computation machinery
(`read_address_register`/`write_address_register`) unchanged — the
decrement always happens conceptually before the Memory access, and
the register is only actually updated after a successful read.

## Failure mode

The single fallible operation is the source read at the new
(decremented) address. On failure, `An` is NOT decremented and `cpu`
is left completely unchanged.

## A7 byte-size exception

Not yet relevant at `.L` size — MOVE's own R0035 finding (A7 always
decrements by 2 for a byte-sized predecrement) applies only to a
byte-sized wave. Deferred explicitly to SUB's own eventual byte/word
Predecrement Release.
