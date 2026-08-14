# CLR.B/W, NOT.B/W — Semantics

## Encoding

```
CLR.B Dn: 0100 0010 00 000 rrr
CLR.W Dn: 0100 0010 01 000 rrr
NOT.B Dn: 0100 0110 00 000 rrr
NOT.W Dn: 0100 0110 01 000 rrr
```

Same MASK (`0xFFF8`) as the already-established `.L` forms; only the
size field (bits 7-6) changes: `00`=byte, `01`=word (vs `10`=long).

`AM_CPU_OPCODE_CLR_B_MATCH = 0x4200`, `AM_CPU_OPCODE_CLR_W_MATCH =
0x4240` (both from `0x4280`). `AM_CPU_OPCODE_NOT_B_MATCH = 0x4600`,
`AM_CPU_OPCODE_NOT_W_MATCH = 0x4640` (both from `0x4680`).

## Execution

```
CLR.B Dn: D[reg] = (D[reg] & 0xFFFFFF00) | 0x00
CLR.W Dn: D[reg] = (D[reg] & 0xFFFF0000) | 0x0000
NOT.B Dn: byte_result = ~(D[reg] & 0xFF); D[reg] = (D[reg] & 0xFFFFFF00) | byte_result
NOT.W Dn: word_result = ~(D[reg] & 0xFFFF); D[reg] = (D[reg] & 0xFFFF0000) | word_result

CLR: N/Z computed as if from a fixed literal zero (N always clear, Z always set) - width-independent
NOT: N/Z computed from the sign-extended narrow result (int8_t/int16_t -> int32_t)
V and C unconditionally cleared, X unaffected, every other register untouched
pc += 2 (no extension words at any size)
```

## No fallible operations

Register-direct addressing has no Memory access at all — neither
handler can fail once dispatched.
