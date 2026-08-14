# SUB.L (d8,An,Xn),Dn — Semantics

## Encoding

```
1001 DDD 010 110 AAA
```

Same shape as R0087's own plain-indirect form, only the effective-
address mode field (bits 5-3) changes: `110` (Indexed), versus `010`
(plain indirect, R0087).

`AM_CPU_OPCODE_SUB_L_IX_DN_MASK = 0xF1F8`, `MATCH = 0x90B0`.

Followed by one 16-bit brief extension word at `pc+2`:

```
bit 15:    index register type (0 = Dn, 1 = An)
bits 14-12: index register number
bit 11:    index size (0 = sign-extended word, 1 = full long)
bits 10-8: always zero on the plain MC68000 (no scale factor)
bits 7-0:  8-bit signed displacement
```

## Execution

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

b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 4
```

Reuses MOVE's own R0041 Indexed address-computation machinery
(`read_address_register` for both the base and, when selected, the
index register) unchanged — the same "reuse across mnemonic boundary"
pattern already confirmed at ADD's own R0072.

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## No A7 exception on the base; the index CAN be A7

Indexed addressing has no auto-modify side effect at all on the base
register. The index register can independently be A7 — `read_address_
register`'s own existing A7-aliasing (usp/ssp) applies identically
whether the register plays the base role or the index role.
