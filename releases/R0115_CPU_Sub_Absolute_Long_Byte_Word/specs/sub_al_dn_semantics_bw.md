# SUB.B/W (xxx).L,Dn — Semantics

## Encoding

```
SUB.B: 1001 DDD 000 111 001
SUB.W: 1001 DDD 001 111 001
```

Same shape as R0113's own `.L` Absolute Long read form, only the
opmode field's own top nibble changes: `000`=byte, `001`=word (vs
`010`=long, R0113).

`AM_CPU_OPCODE_SUB_B_AL_DN_MASK = 0xF1FF`, `MATCH = 0x9039`.
`AM_CPU_OPCODE_SUB_W_AL_DN_MASK = 0xF1FF`, `MATCH = 0x9079`.

Followed by a 32-bit extension value at `pc+2`, interpreted directly
as the effective address — no sign-extension.

## Execution (byte shown; word identical with 16-bit width)

```
address = Memory32[pc + 2]         (fallible read #1)

b = Memory8[address]               (fallible read #2)
a = D[Dn] & 0xFF
byte_result = a - b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z/V/C/X computed exactly as R0089's own byte/word finding
pc += 6
```

No `read_address_register` call at all: the effective address IS the
32-bit value read directly, reused unchanged from R0113's own finding,
combined with R0089's own narrow-read shape.

## Failure mode

Two fallible operations, in order:

1. The address-word read at `pc+2` (4 bytes).
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

Same by-construction reason as R0113's own read direction — no
register operand at all, re-confirmed at byte/word width.
