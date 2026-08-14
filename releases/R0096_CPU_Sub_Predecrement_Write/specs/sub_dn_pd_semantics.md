# SUB.L Dn,-(An) — Semantics

## Encoding

```
1001 SSS 110 100 AAA
```

Same shape as R0095's own read-direction form (`1001 DDD 010 100 AAA`),
only the opmode field (bits 8-6) changes from `010` (read direction,
result to Dn) to `110` (write direction, result to Memory) — the same
`+0x100` step confirmed at every prior SUB write-direction wave
(R0088, R0090, R0093, R0094).

`AM_CPU_OPCODE_SUB_L_DN_PD_MASK = 0xF1F8`, `MATCH = 0x91A0` (from
`0x90A0`).

## Execution — decrement before access, write-back only on success

```
new_address = An - 4   (computed first, into a local variable)
src = D[Dn]
dst = Memory[new_address]        (fallible read #1)
result = dst - src
Memory[new_address] = result     (fallible write #2)
An = new_address                 (only after the WRITE succeeds)
N/Z/V/C/X computed exactly as R0088's own write-direction finding
pc += 2
```

Reuses R0095's own decrement-before-access ordering unchanged, and
R0088's own SUB write-direction read-modify-write shape unchanged
(re-confirmed fresh via Musashi's `M68KMAKE_OP(sub, 32, ., pd)` for
this Release, as at every prior SUB write-direction wave).

## Failure modes

Two fallible operations, in order:

1. The destination read at the new (decremented) address. On failure,
   `An` is NOT decremented, and `cpu` is left completely unchanged.
2. The destination write at that same address. On failure, `An` is
   STILL NOT decremented (the write-back happens only after this step
   succeeds), and `Dn`/`cpu` are otherwise unchanged.

## A7 byte-size exception

Not yet relevant at `.L` size — deferred explicitly to SUB's own
eventual byte/word Predecrement write-direction Release, mirroring
R0095's own deferral for the read direction.
