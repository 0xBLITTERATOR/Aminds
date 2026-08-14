# SUB.B/W Dn,(xxx).L — Semantics

## Encoding

```
SUB.B: 1001 SSS 100 111 001
SUB.W: 1001 SSS 101 111 001
```

Same shape as R0114's own `.L` Absolute Long write form, only the
opmode field's own top nibble changes: `100`=byte, `101`=word (vs
`110`=long, R0114).

`AM_CPU_OPCODE_SUB_B_DN_AL_MASK = 0xF1FF`, `MATCH = 0x9139`.
`AM_CPU_OPCODE_SUB_W_DN_AL_MASK = 0xF1FF`, `MATCH = 0x9179`.

Followed by a 32-bit extension value at `pc+2`, interpreted directly
as the effective address — no sign-extension.

## Execution (byte shown; word identical with 16-bit width)

```
address = Memory32[pc + 2]         (fallible read #1)
b = D[Dn] & 0xFF

a = Memory8[address]               (fallible read #2)
byte_result = a - b
Memory8[address] = byte_result     (fallible write #3)
N/Z/V/C/X computed exactly as R0090's own byte/word finding
pc += 6
```

No `read_address_register` call at all: the effective address IS the
32-bit value read directly, reused unchanged from R0114's own finding,
combined with R0090's own narrow-width read-modify-write finding.

## Failure mode

Three fallible operations, in order:

1. The address-word read at `pc+2` (4 bytes).
2. The destination read at the effective address.
3. The destination write at that SAME effective address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

Same by-construction reason as R0114's own write direction — no
register operand at all, re-confirmed at byte/word width.
