# SUB.L Dn,(d16,An) — Semantics

## Encoding

```
1001 SSS 110 101 AAA
```

Same shape as R0099's own read-direction form (`1001 DDD 010 101 AAA`),
only the opmode field (bits 8-6) changes from `010` (read direction,
result to Dn) to `110` (write direction, result to Memory) — the same
`+0x100` step confirmed at every prior SUB write-direction wave. Also
the same shape as R0088's own plain-indirect write form (opmode `110`,
ea-mode `010`→`101`).

`AM_CPU_OPCODE_SUB_L_DN_DI_MASK = 0xF1F8`, `MATCH = 0x91A8` (from
`0x9190`).

## Execution — extension word first, then read-modify-write

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend(ext_word)
base = An
address = base + displacement
src = D[Dn]
dst = Memory32[address]            (fallible read #2)
result = dst - src
Memory32[address] = result         (fallible write #3)
N/Z/V/C/X computed exactly as R0088's own write-direction finding
pc += 4
```

Reuses R0099's own extension-word-fetch-first ordering unchanged, and
R0088's own SUB write-direction read-modify-write shape unchanged.

## Failure modes

Three fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The destination read at the effective address.
3. The destination write at that same address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced, even if earlier operations already succeeded — nothing
commits until all three succeed. In this project's own flat Memory
model, the destination read and write share one bounds check at one
address, so a genuinely separate "read succeeds, write fails" scenario
does not exist — only the extension-word-read failure and the
destination-read failure are independently reachable.

## No A7 exception

Displacement addressing has no auto-modify side effect in either
direction.
