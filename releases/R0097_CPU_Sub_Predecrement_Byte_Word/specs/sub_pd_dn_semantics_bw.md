# SUB.B -(An),Dn / SUB.W -(An),Dn — Semantics

## Encoding

```
SUB.B -(An),Dn: 1001 DDD 000 100 AAA
SUB.W -(An),Dn: 1001 DDD 001 100 AAA
```

Same shape as R0095's own `.L` form (`1001 DDD 010 100 AAA`), only the
opmode field (bits 8-6) changes: `000`=byte, `001`=word (vs `010`=
long). `AM_CPU_OPCODE_SUB_B_PD_DN_MASK = 0xF1F8`, `MATCH = 0x9020`.
`AM_CPU_OPCODE_SUB_W_PD_DN_MASK = 0xF1F8`, `MATCH = 0x9060`.

## Execution — decrement before access, genuine narrow read

```
new_address = An - predecrement_byte_amount(An)   [byte size: 1, or 2 if An is A7]
new_address = An - 2                                [word size: always 2]
b = Memory[new_address]      (m68ki_read_8 / m68ki_read_16 - genuine narrow read)
An = new_address              (only after a successful read)
a = D[Dn] & <size mask>
result = a - b
D[Dn] = (D[Dn] & ~<size mask>) | result
N/Z/V/C/X computed exactly as R0089's own byte/word finding
pc += 2
```

Reuses R0095's own decrement-before-access ordering unchanged.

## The A7 byte-size predecrement exception

Re-confirmed for SUB for the first time at this Release (R0095/R0096
were `.L`-only, where the exception is not observable): a byte-sized
predecrement of A7 specifically decrements by 2, not 1, keeping the
stack pointer word-aligned — the same hardware reason applies
regardless of mnemonic (MOVE, ADD, or SUB), since An is aliased to the
same physical A7. Reuses `predecrement_byte_amount` (MOVE's own R0035,
file-local to `am_cpu.c`) completely unchanged. Word size needs no
equivalent handling — the decrement (2) is already even for every
register.

## Failure mode

The single fallible operation is the source read at the new
(decremented) address. On failure, `An` is NOT decremented and `cpu`
is left completely unchanged.
