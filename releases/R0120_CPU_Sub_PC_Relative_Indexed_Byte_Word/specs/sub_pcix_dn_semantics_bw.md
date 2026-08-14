# SUB.B/W (d8,PC,Xn),Dn — Semantics

## Encoding

```
SUB.B (d8,PC,Xn),Dn: 1001 DDD 000 111 011
SUB.W (d8,PC,Xn),Dn: 1001 DDD 001 111 011
```

Same shape as R0119's own `.L` form, only the opmode field (bits 8-6)
changes: `000`=byte, `001`=word (vs `010`=long).

`AM_CPU_OPCODE_SUB_B_PCIX_DN_MASK = 0xF1FF`, `MATCH = 0x903B`.
`AM_CPU_OPCODE_SUB_W_PCIX_DN_MASK = 0xF1FF`, `MATCH = 0x907B`.

Followed by one 16-bit brief extension word at `pc+2`, exactly as
R0119's own `.L` form (same sub-field layout as R0105's own Indexed
addressing).

## Execution (byte shown; word identical with 16-bit width)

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

b = Memory8[address]               (fallible read #2)
a = D[Dn] & 0xFF
byte_result = a - b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z/V/C/X computed exactly as R0014's own SUB.B/W formula
pc += 4
```

No `read_address_register` call for the BASE at either size — but IS
still called for the INDEX role, identical to R0119's own finding.

## No write direction

Unchanged from R0119's own finding, re-confirmed here for both narrow
sizes via the cached Musashi source's general `sub 8/16 er .`
catch-all rows (source-only, no write-direction counterpart exists).

## Failure mode

Two fallible operations per size, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read (narrow width).

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing

NOT APPLICABLE to the base at either size (same reason as R0119).
APPLICABLE to the INDEX register role — reused from R0105/R0119.
