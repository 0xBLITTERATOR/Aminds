# SUB.L Dn,(xxx).W — Semantics

## Encoding

```
1001 SSS 110 111 000
```

Same shape as R0109's own read form, only the opmode field changes:
`110` (long, `Dn,<ea>`, same as R0088) vs `010` (long, `<ea>,Dn`,
R0109).

`AM_CPU_OPCODE_SUB_L_DN_AW_MASK = 0xF1FF`, `MATCH = 0x91B8`.

Followed by one 16-bit extension word at `pc+2`, interpreted as a
signed 16-bit value.

## Execution

```
ext_word = Memory16[pc + 2]                    (fallible read #1)
address = sign_extend32(ext_word)
b = D[Dn]

a = Memory32[address]                          (fallible read #2)
result = a - b
Memory32[address] = result                     (fallible write #3)
N/Z/V/C/X computed exactly as R0088's own plain-indirect finding
pc += 4
```

No `read_address_register` call at all: the effective address IS the
sign-extended extension word, reused unchanged from R0109's own
finding, combined with R0100's own extension-word-first read-modify-
write ordering.

## Failure mode

Three fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The destination read at the effective address.
3. The destination write at that SAME effective address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

Same reason as R0109's own read direction — no register operand at
all.
