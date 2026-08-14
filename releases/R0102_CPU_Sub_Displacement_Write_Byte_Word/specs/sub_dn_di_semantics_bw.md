# SUB.B Dn,(d16,An) / SUB.W Dn,(d16,An) — Semantics

## Encoding

```
SUB.B Dn,(d16,An): 1001 SSS 100 101 AAA
SUB.W Dn,(d16,An): 1001 SSS 101 101 AAA
```

Same shape as R0101's own byte/word read-direction forms
(`1001 DDD 000/001 101 AAA`), only the opmode field (bits 8-6) changes:
`100`=byte write, `101`=word write (vs `000`/`001` read). Also the
same shape as R0100's own `.L` write form (`1001 SSS 110 101 AAA`),
opmode `110`→`100`/`101`. `AM_CPU_OPCODE_SUB_B_DN_DI_MASK = 0xF1F8`,
`MATCH = 0x9128`. `AM_CPU_OPCODE_SUB_W_DN_DI_MASK = 0xF1F8`,
`MATCH = 0x9168`.

## Execution — extension word first, then genuine narrow read-modify-write

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend(ext_word)
address = An + displacement
src = D[Dn] & <size mask>
dst = Memory[address]              (fallible read #2, genuine narrow read)
result = dst - src
Memory[address] = result           (fallible write #3, genuine narrow write)
N/Z/V/C/X computed exactly as R0090's own byte/word write-direction finding
pc += 4
```

Combines R0100's own `.L`-size write-direction ordering (extension
word fetched first, then the read-modify-write pair) with R0090's own
byte/word write-direction finding for plain indirect.

## Failure modes

Three fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The destination read at the effective address.
3. The destination write at that same address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced. In this project's own flat Memory model, the destination
read and write share one bounds check at one address, so a genuinely
separate "read succeeds, write fails" scenario does not exist.

## No A7 exception

Displacement addressing has no auto-modify side effect in either
direction.
