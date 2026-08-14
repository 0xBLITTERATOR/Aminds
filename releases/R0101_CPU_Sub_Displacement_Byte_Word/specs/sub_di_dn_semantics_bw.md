# SUB.B (d16,An),Dn / SUB.W (d16,An),Dn — Semantics

## Encoding

```
SUB.B (d16,An),Dn: 1001 DDD 000 101 AAA
SUB.W (d16,An),Dn: 1001 DDD 001 101 AAA
```

Same shape as R0099's own `.L` form (`1001 DDD 010 101 AAA`), only the
opmode field (bits 8-6) changes: `000`=byte, `001`=word (vs `010`=
long). `AM_CPU_OPCODE_SUB_B_DI_DN_MASK = 0xF1F8`, `MATCH = 0x9028`.
`AM_CPU_OPCODE_SUB_W_DI_DN_MASK = 0xF1F8`, `MATCH = 0x9068`.

## Execution — extension word first, then genuine narrow read

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend(ext_word)
address = An + displacement
b = Memory[address]                (fallible read #2, genuine narrow read)
a = D[Dn] & <size mask>
result = a - b
D[Dn] = (D[Dn] & ~<size mask>) | result
N/Z/V/C/X computed exactly as R0089's own byte/word finding
pc += 4
```

Reuses R0099's own extension-word-fetch-first ordering unchanged.

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The source read at the effective address.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## No A7 exception

Displacement addressing has no auto-modify side effect at all.
