# SUB.B/W (An)+,Dn — Semantics

## Encoding

```
SUB.B (An)+,Dn: 1001 DDD 000 011 AAA
SUB.W (An)+,Dn: 1001 DDD 001 011 AAA
```

Same shape as R0091's own `.L` form, only the opmode field (bits 8-6)
changes: `000` (byte), `001` (word), versus `.L`'s own `010`.

`AM_CPU_OPCODE_SUB_B_PI_DN_MASK = 0xF1F8`, `MATCH = 0x9018`.
`AM_CPU_OPCODE_SUB_W_PI_DN_MASK = 0xF1F8`, `MATCH = 0x9058`.

## Execution

```
address = An (the CURRENT value)
b = Memory[address] (narrow read: 8 or 16 bits)
An = address + increment   (only after a successful read)
a = D[Dn] (narrowed to the operand's own size)
result = a - b
D[Dn] = (D[Dn] with its own low byte/word replaced by result)
N/Z/V/C/X computed at the narrow width, same formula as SUB.B/W
    Dn,Dn (R0014)
pc += 2
```

## The A7 byte-size exception

```
increment = (size == byte && reg == A7) ? 2 : operand_size_in_bytes
```

Reuses `postincrement_byte_amount` (R0031, file-local to `am_cpu.c`)
unchanged. Word size needs no special handling since 2 is already
even for every register.

## Failure mode

The single fallible operation, at each size, is the narrow Memory
read at the CURRENT address held in `An`. On failure, `An` is NOT
incremented and `cpu` is left completely unchanged.

## Deliberately out of scope

`SUB.B/W Dn,(An)+` — deferred to its own future Release, per the
reasoning in this Release's own main document Section 2 (a deliberate
divergence from ADD's own R0065 bundling).
