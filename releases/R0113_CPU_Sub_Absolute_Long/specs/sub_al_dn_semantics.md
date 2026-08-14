# SUB.L (xxx).L,Dn — Semantics

## Encoding

```
1001 DDD 010 111 001
```

Same shape as R0109's own Absolute Short read form, only the sub-mode
field (bits 2-0) changes: `001` (Absolute Long) vs `000` (Absolute
Short, R0109).

`AM_CPU_OPCODE_SUB_L_AL_DN_MASK = 0xF1FF`, `MATCH = 0x90B9`.

Followed by a 32-bit extension value at `pc+2` (spanning two
consecutive 16-bit extension words), interpreted directly as the
effective address — no sign-extension.

## Execution

```
address = Memory32[pc + 2]         (fallible read #1)

b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 6
```

No `read_address_register` call at all: the effective address IS the
32-bit value read directly, reused unchanged from ADD's own R0078/
MOVE's own R0049 finding.

## Failure mode

Two fallible operations, in order:

1. The address-word read at `pc+2` (4 bytes).
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## No sign-extension

Unlike Absolute Short (R0109), the 32-bit value read directly IS the
address — there is nothing to sign-extend since the value is already
full-width. A high-bit-set low byte (e.g. `0x00000080`) must NOT be
misread as a sign bit.

## A7 aliasing: not applicable

Same by-construction reason as Absolute Short — no register operand
at all.
