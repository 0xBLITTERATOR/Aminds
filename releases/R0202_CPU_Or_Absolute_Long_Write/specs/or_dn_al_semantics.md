# OR.L Dn,(xxx).L — Semantics

## Encoding

```
1000 DDD 110 111 001 + 32-bit absolute-address extension (two words)
```

The write-direction mirror of OR.L (xxx).L,Dn (R0201), mirroring
AND's own R0169 establishment pattern. `MASK = 0xF1FF` (identical to
R0201's own mask, unchanged). `MATCH = 0x81B9` (from R0201's own
`MATCH = 0x80B9` via the established `+0x100` write-opmode step),
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9`.

## Execution

```
address = Memory32[pc+2]               (fallible operation #1, single big-endian 32-bit read)
src = D[Dn]
dst = Memory32[address]                (fallible operation #2)
result = src | dst
Memory32[address] = result             (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 6
```

Combines R0198's own extension-word-first read-modify-write ordering
with R0201's own single-32-bit-read, no-sign-extension address
computation. THREE fallible Memory operations (address-word read,
destination read, destination write), the read and write sharing one
bounds check at the same address (the "shared bounds check" finding,
re-confirmed) — re-verified fresh via direct inspection of AND's own
`handle_and_l_dn_al`, not assumed from the READ direction's own
TWO-operation count.

## A7 aliasing: NOT APPLICABLE

Re-confirmed for the WRITE direction too — Absolute Long has no
register operand at all, the same construction reason established at
R0197/R0201.

## CCR

Reuses R0178's own write-direction formula unchanged.

## Non-collision

Confirmed against OR.L (xxx).L,Dn (R0201, opmode `010`), OR.L
Dn,(xxx).W (R0198, sub-mode `000`), OR.L Dn,(An) (R0178, ea-mode
`010`), OR.L Dn,Dn (R0016, mode `000`), and DIVU.W's own opmode-011
shape.
