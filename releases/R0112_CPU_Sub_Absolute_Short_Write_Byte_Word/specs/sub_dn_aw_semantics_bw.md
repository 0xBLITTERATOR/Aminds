# SUB.B/W Dn,(xxx).W — Semantics

## Encoding

```
SUB.B: 1001 SSS 100 111 000
SUB.W: 1001 SSS 101 111 000
```

Same shape as R0110's own `.L` Absolute Short write form, only the
opmode field's own top nibble changes: `100`=byte, `101`=word (vs
`110`=long, R0110).

`AM_CPU_OPCODE_SUB_B_DN_AW_MASK = 0xF1FF`, `MATCH = 0x9138`.
`AM_CPU_OPCODE_SUB_W_DN_AW_MASK = 0xF1FF`, `MATCH = 0x9178`.

Followed by one 16-bit extension word at `pc+2`, interpreted as a
signed 16-bit value.

## Execution (byte shown; word identical with 16-bit width)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
address = sign_extend32(ext_word)
b = D[Dn] & 0xFF

a = Memory8[address]               (fallible read #2)
byte_result = a - b
Memory8[address] = byte_result     (fallible write #3)
N/Z/V/C/X computed exactly as R0090's own byte/word finding
pc += 4
```

No `read_address_register` call at all: the effective address IS the
sign-extended extension word, reused unchanged from R0110's own
finding, combined with R0090's own narrow-width read-modify-write
finding.

## Failure mode

Three fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The destination read at the effective address.
3. The destination write at that SAME effective address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced. In this project's own flat Memory model, the destination
read and write share one bounds check at one address, so a genuinely
separate "read succeeds, write fails" scenario does not exist — the
same finding already documented at R0088/R0093/R0096/R0100/R0106/
R0110.

## A7 aliasing: not applicable

Same reason as R0110's own read direction — no register operand at
all, re-confirmed at byte/word width.
