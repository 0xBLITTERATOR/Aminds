# SUB.L Dn,(xxx).L — Semantics

## Encoding

```
1001 SSS 110 111 001
```

Same shape as R0113's own read form, only the opmode field changes:
`110` (long, `Dn,<ea>`, same as R0088) vs `010` (long, `<ea>,Dn`,
R0113).

`AM_CPU_OPCODE_SUB_L_DN_AL_MASK = 0xF1FF`, `MATCH = 0x91B9`.

Followed by a 32-bit extension value at `pc+2`, interpreted directly
as the effective address — no sign-extension.

## Execution

```
address = Memory32[pc + 2]         (fallible read #1)
b = D[Dn]

a = Memory32[address]              (fallible read #2)
result = a - b
Memory32[address] = result         (fallible write #3)
N/Z/V/C/X computed exactly as R0088's own plain-indirect finding
pc += 6
```

No `read_address_register` call at all: the effective address IS the
32-bit value read directly, reused unchanged from R0113's own finding,
combined with R0110's own extension-word-first read-modify-write
ordering.

## Failure mode

Three fallible operations, in order:

1. The address-word read at `pc+2` (4 bytes).
2. The destination read at the effective address.
3. The destination write at that SAME effective address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## No sign-extension

Unlike Absolute Short (R0109-R0112), the 32-bit value read directly IS
the address — there is nothing to sign-extend, re-confirmed on the
write direction too.

## A7 aliasing: not applicable

Same by-construction reason as Absolute Short and R0113's own read
direction — no register operand at all.
