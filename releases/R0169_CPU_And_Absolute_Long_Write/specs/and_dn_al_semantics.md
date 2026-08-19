# AND.L Dn,(xxx).L — Semantics

## Encoding

```
1100 DDD 110 111 001 + 32-bit absolute-address extension (two words)
```

The write-direction mirror of AND.L (xxx).L,Dn (R0168), mirroring
ADD's own R0079 establishment pattern. `MASK = 0xF1FF` (identical to
R0168's own mask, unchanged). `MATCH = 0xC1B9` (from R0168's own
`MATCH = 0xC0B9` via the established `+0x100` write-opmode step),
cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_DN_AL_MATCH = 0xD1B9`.

## Execution

```
address = Memory32[pc+2]               (fallible operation #1, single big-endian 32-bit read)
src = D[Dn]
dst = Memory32[address]                (fallible operation #2)
result = src & dst
Memory32[address] = result             (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 6
```

Combines R0165's own extension-word-first read-modify-write ordering
with R0168's own single-32-bit-read, no-sign-extension address
computation. THREE fallible Memory operations (address-word read,
destination read, destination write), the read and write sharing one
bounds check at the same address (the "shared bounds check" finding,
re-confirmed) — re-verified fresh via direct inspection of ADD's own
`handle_add_l_dn_al`, not assumed from the READ direction's own
TWO-operation count.

## A7 aliasing: NOT APPLICABLE

Re-confirmed for the WRITE direction too — Absolute Long has no
register operand at all, the same construction reason established at
R0164/R0168.

## CCR

Reuses R0145's own write-direction formula unchanged.

## Non-collision

Confirmed against AND.L (xxx).L,Dn (R0168, opmode `010`), AND.L
Dn,(xxx).W (R0165, sub-mode `000`), AND.L Dn,(An) (R0145, ea-mode
`010`), AND.L Dn,Dn (R0016, mode `000`), and MULU.W's own opmode-011
shape.
