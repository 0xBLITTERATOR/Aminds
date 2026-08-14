# SUB.B/W (xxx).W,Dn — Semantics

## Encoding

```
SUB.B: 1001 DDD 000 111 000
SUB.W: 1001 DDD 001 111 000
```

Same shape as R0109's own `.L` Absolute Short read form, only the
opmode field's own top nibble changes: `000`=byte, `001`=word (vs
`010`=long, R0109).

`AM_CPU_OPCODE_SUB_B_AW_DN_MASK = 0xF1FF`, `MATCH = 0x9038`.
`AM_CPU_OPCODE_SUB_W_AW_DN_MASK = 0xF1FF`, `MATCH = 0x9078`.

Followed by one 16-bit extension word at `pc+2`, interpreted as a
signed 16-bit value.

## Execution (byte shown; word identical with 16-bit width)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
address = sign_extend32(ext_word)

b = Memory8[address]               (fallible read #2)
a = D[Dn] & 0xFF
byte_result = a - b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z/V/C/X computed exactly as R0089's own byte/word finding
pc += 4
```

No `read_address_register` call at all: the effective address IS the
sign-extended extension word, reused unchanged from R0109's own
finding, combined with R0089's own narrow-read shape.

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

Same reason as R0109's own read direction — no register operand at
all, re-confirmed at byte/word width.
