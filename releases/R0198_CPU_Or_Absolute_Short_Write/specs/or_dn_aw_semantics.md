# OR.L Dn,(xxx).W — Semantics

## Encoding

```
1000 DDD 110 111 000 + 16-bit absolute-address extension word
```

The write-direction mirror of OR.L (xxx).W,Dn (R0197), mirroring
AND's own R0165 establishment pattern. `MASK = 0xF1FF` (identical to
R0197's own mask, unchanged). `MATCH = 0x81B8` (from R0197's own
`MATCH = 0x80B8` via the established `+0x100` write-opmode step),
cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8`.

## Execution

```
ext_word = Memory16[pc+2]              (fallible operation #1)
address = sign_extend_16_to_32(ext_word)
src = D[Dn]
dst = Memory32[address]                (fallible operation #2)
result = src | dst
Memory32[address] = result             (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

Combines R0190's own extension-word-first read-modify-write ordering
with R0197's own no-base-register address computation. THREE fallible
Memory operations (extension word, destination read, destination
write), the read and write sharing one bounds check at the same
address (the "shared bounds check" finding, re-confirmed).

## A7 aliasing: NOT APPLICABLE

Re-confirmed for the WRITE direction too — Absolute Short has no
register operand at all, the same construction reason established at
R0197.

## CCR

Reuses R0178's own write-direction formula unchanged.

## Non-collision

Confirmed against OR.L (xxx).W,Dn (R0197, opmode `010`), OR.L
Dn,(An) (R0178, ea-mode `010`), OR.L Dn,Dn (R0016, mode `000`), and
DIVU.W's own opmode-011 shape.
