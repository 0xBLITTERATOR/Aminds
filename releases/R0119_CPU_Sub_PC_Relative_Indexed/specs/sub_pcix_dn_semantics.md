# SUB.L (d8,PC,Xn),Dn — Semantics

## Encoding

```
1001 DDD 010 111 011
```

Same shape as R0117's own PC-relative Displacement, only the sub-mode
field (bits 2-0) changes: `011` (PC-relative indexed) vs `010`
(PC-relative displacement).

`AM_CPU_OPCODE_SUB_L_PCIX_DN_MASK = 0xF1FF`, `MATCH = 0x90BB`.

Followed by one 16-bit brief extension word at `pc+2`, with the SAME
sub-field layout R0105's own Indexed addressing already established:

```
bit 15:    index register type (0=Dn, 1=An)
bits 14-12: index register number
bit 11:    index size (0=sign-extended word, 1=long)
bits 7-0:  signed 8-bit displacement
```

## Execution

```
ext_word = Memory16[pc + 2]                        (fallible read #1)

index_is_an = bit 15 of ext_word
index_reg   = bits 14-12 of ext_word
index_is_long = bit 11 of ext_word
disp8 = sign_extend(bits 7-0 of ext_word)

index_value = index_is_an ? read_address_register(cpu, index_reg)
                           : D[index_reg]
if (!index_is_long) index_value = sign_extend_16(index_value)

base = pc + 2                      (the address of the extension word ITSELF)
address = base + index_value + disp8

b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 4
```

No `read_address_register` call for the BASE (the base is
`cpu->pc + 2`) — but `read_address_register` IS still called for the
INDEX role when the index type bit selects an address register,
exactly as R0105's own handler already does.

## No write direction

Same PC-relative-family real-hardware constraint already independently
confirmed for SUB at R0117. Re-confirmed here via the cached Musashi
source: the `sub 32 re .` row's own allowed-ea legend (`A+-DXWL...`)
omits the lowercase `x` letter present in the read-direction row's own
legend (`A+-DXWLdxI`).

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing

NOT APPLICABLE to the base (there is no base register at all, same
reason as R0117). APPLICABLE to the INDEX register role — reused from
R0105 — which CAN be A7, correctly aliasing to usp/ssp per privilege
mode exactly as R0105's own dedicated A7-as-index tests already
establish.
