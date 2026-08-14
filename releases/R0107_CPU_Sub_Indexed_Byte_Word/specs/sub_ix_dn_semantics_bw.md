# SUB.B/W (d8,An,Xn),Dn — Semantics

## Encoding

```
SUB.B: 1001 DDD 000 110 AAA
SUB.W: 1001 DDD 001 110 AAA
```

Same shape as R0105's own `.L` Indexed read form, only the opmode
field's own top nibble changes: `000`=byte, `001`=word (vs `010`=long,
R0105).

`AM_CPU_OPCODE_SUB_B_IX_DN_MASK = 0xF1F8`, `MATCH = 0x9030`.
`AM_CPU_OPCODE_SUB_W_IX_DN_MASK = 0xF1F8`, `MATCH = 0x9070`.

Followed by one 16-bit brief extension word at `pc+2`, identical
format to R0105's own finding:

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

base = An[reg_src_an]
address = base + index_value + disp8

b = Memory8[address]               (fallible read #2)
a = D[Dn] & 0xFF
byte_result = a - b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z/V/C/X computed exactly as R0089's own byte/word finding
pc += 4
```

Reuses R0105's own Indexed address-computation machinery
(`read_address_register` for both the base and, when selected, the
index register) unchanged, combined with R0089's own narrow-read
finding — the same "reuse across mnemonic/mechanism boundary" pattern
already confirmed at ADD's own R0074.

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## No A7 exception on the base; the index CAN be A7

Indexed addressing has no auto-modify side effect at all on the base
register. The index register can independently be A7 —
`read_address_register`'s own existing A7-aliasing (usp/ssp) applies
identically whether the register plays the base role or the index
role, re-confirmed at byte/word width.
