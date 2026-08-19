# AND.L Dn,(xxx).W — Semantics

## Encoding

```
1100 DDD 110 111 000 + 16-bit absolute-address extension word
```

The write-direction mirror of AND.L (xxx).W,Dn (R0164), mirroring
ADD's own R0076 establishment pattern. `MASK = 0xF1FF` (identical to
R0164's own mask, unchanged). `MATCH = 0xC1B8` (from R0164's own
`MATCH = 0xC0B8` via the established `+0x100` write-opmode step),
cross-checked against ADD's own actual
`AM_CPU_OPCODE_ADD_L_DN_AW_MATCH = 0xD1B8`.

## Execution

```
ext_word = Memory16[pc+2]              (fallible operation #1)
address = sign_extend_16_to_32(ext_word)
src = D[Dn]
dst = Memory32[address]                (fallible operation #2)
result = src & dst
Memory32[address] = result             (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

Combines R0157's own extension-word-first read-modify-write ordering
with R0164's own no-base-register address computation. THREE fallible
Memory operations (extension word, destination read, destination
write), the read and write sharing one bounds check at the same
address (the "shared bounds check" finding, re-confirmed).

## A7 aliasing: NOT APPLICABLE

Re-confirmed for the WRITE direction too — Absolute Short has no
register operand at all, the same construction reason established at
R0164.

## CCR

Reuses R0145's own write-direction formula unchanged.

## Non-collision

Confirmed against AND.L (xxx).W,Dn (R0164, opmode `010`), AND.L
Dn,(An) (R0145, ea-mode `010`), AND.L Dn,Dn (R0016, mode `000`), and
MULU.W's own opmode-011 shape.
