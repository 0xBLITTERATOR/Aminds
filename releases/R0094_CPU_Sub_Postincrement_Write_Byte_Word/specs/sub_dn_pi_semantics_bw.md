# SUB.B/W Dn,(An)+ — Semantics

## Encoding

```
SUB.B Dn,(An)+: 1001 SSS 100 011 AAA
SUB.W Dn,(An)+: 1001 SSS 101 011 AAA
```

Same shape as R0093's own `.L` form, only the opmode field (bits 8-6)
changes: `100` (byte), `101` (word), versus `.L`'s own `110`.

`AM_CPU_OPCODE_SUB_B_DN_PI_MASK = 0xF1F8`, `MATCH = 0x9118`.
`AM_CPU_OPCODE_SUB_W_DN_PI_MASK = 0xF1F8`, `MATCH = 0x9158`.

## Execution — read-modify-write plus postincrement

```
address = An (the CURRENT value)
src = D[Dn] (narrowed to the operand's own size)
dst = Memory[address] (narrow read: 8 or 16 bits, the OLD value)
result = dst - src (narrow-width subtraction)
Memory[address] = result (narrow write)
An = address + increment   (only after a successful write)
N/Z/V/C/X computed at the narrow width, same formula as SUB.B/W
    Dn,Dn (R0014)
pc += 2
```

## The A7 byte-size exception

```
increment = (size == byte && reg == A7) ? 2 : operand_size_in_bytes
```

Reuses `postincrement_byte_amount` (R0031) unchanged, applied to the
DESTINATION register role for the first time in SUB's own history.
Word size needs no special handling.

## Failure modes

Two Memory operations per size at the SAME address (destination read,
then destination write). A successful read implies a successful write
in this project's own flat Memory model.
