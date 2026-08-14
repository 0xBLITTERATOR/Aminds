# SUB.B/W Dn,(An) — Semantics

## Encoding

```
SUB.B Dn,(An): 1001 SSS 100 010 AAA
SUB.W Dn,(An): 1001 SSS 101 010 AAA
```

Same shape as R0088's own `.L` form, only the opmode field (bits 8-6)
changes: `100` (byte), `101` (word), versus `.L`'s own `110`.

`AM_CPU_OPCODE_SUB_B_DN_AI_MASK = 0xF1F8`, `MATCH = 0x9110`.
`AM_CPU_OPCODE_SUB_W_DN_AI_MASK = 0xF1F8`, `MATCH = 0x9150`.

## Execution — read-modify-write

Confirmed via the cached Musashi source
(`M68KMAKE_OP(sub, 8, re, .)` / `sub, 16, re, .`):

```
address = An
src = D[Dn] (narrowed to the operand's own size)
dst = Memory[address] (narrow read: 8 or 16 bits, the OLD value)
result = dst - src (narrow-width subtraction)
Memory[address] = result (narrow write)
N/Z/V/C/X computed at the narrow width, same formula as SUB.B/W
    Dn,Dn (R0014)
pc += 2
```

`Dn` (the source) is never modified.

## Failure modes

TWO fallible Memory operations per size at the SAME address: the
destination read, then the destination write. A successful destination
read guarantees a successful destination write in this project's own
flat Memory model, mirroring ADD's own R0062 finding for this
identical ea-mode.

## Register aliasing

`An` may be A7; `read_address_register` resolves A7 to `usp` in user
mode and `ssp` in supervisor mode, unchanged from every prior reuse of
this helper.
