# SUB.B/W Dn,(d8,An,Xn) — Semantics

## Encoding

```
SUB.B: 1001 SSS 100 110 AAA
SUB.W: 1001 SSS 101 110 AAA
```

Same shape as R0106's own `.L` Indexed write form, only the opmode
field's own top nibble changes: `100`=byte, `101`=word (vs `110`=long,
R0106).

`AM_CPU_OPCODE_SUB_B_DN_IX_MASK = 0xF1F8`, `MATCH = 0x9130`.
`AM_CPU_OPCODE_SUB_W_DN_IX_MASK = 0xF1F8`, `MATCH = 0x9170`.

Followed by one 16-bit brief extension word at `pc+2`, identical
format to R0105's/R0106's own finding:

```
bit 15:    index register type (0 = Dn, 1 = An)
bits 14-12: index register number
bit 11:    index size (0 = sign-extended word, 1 = full long)
bits 10-8: always zero on the plain MC68000 (no scale factor)
bits 7-0:  8-bit signed displacement
```

## Execution (byte shown; word identical with 16-bit width)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
index_reg = (ext_word >> 12) & 0x7
index_is_an = (ext_word >> 15) & 0x1
index_is_long = (ext_word >> 11) & 0x1
disp8 = sign_extend(ext_word & 0xFF)

index_value = index_is_an ? An[index_reg] : D[index_reg]
if (!index_is_long) index_value = sign_extend16(index_value)

base = An[reg_dst_an]
address = base + index_value + disp8
b = D[Dn] & 0xFF

a = Memory8[address]               (fallible read #2)
byte_result = a - b
Memory8[address] = byte_result     (fallible write #3)
N/Z/V/C/X computed exactly as R0090's own byte/word finding
pc += 4
```

Reuses R0106's own extension-word-first ordering and R0105's own
Indexed address-computation machinery unchanged, combined with R0090's
own narrow-width read-modify-write finding — the same "reuse across
mnemonic/mechanism boundary" pattern already confirmed at R0107's own
read-direction counterpart.

## Failure mode

Three fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The destination read at the effective address.
3. The destination write at that SAME effective address.

On ANY failure, `cpu` is left completely unmodified and `pc` is NOT
advanced. In this project's own flat Memory model, the destination
read and write share one bounds check at one address, so a genuinely
separate "read succeeds, write fails" scenario does not exist — the
same finding already documented at R0088/R0093/R0096/R0100/R0106.

## No A7 exception on the base; the index CAN be A7

Indexed addressing has no auto-modify side effect at all on the base
register. The index register can independently be A7 —
`read_address_register`'s own existing A7-aliasing (usp/ssp) applies
identically whether the register plays the base role or the index
role, re-confirmed for the write direction at byte/word width.
