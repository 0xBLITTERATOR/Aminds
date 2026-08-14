# SUB.B/W (d16,PC),Dn — Semantics

## Encoding

```
SUB.B (d16,PC),Dn: 1001 DDD 000 111 010
SUB.W (d16,PC),Dn: 1001 DDD 001 111 010
```

Same shape as R0117's own `.L` form, only the opmode field (bits 8-6)
changes: `000`=byte, `001`=word (vs `010`=long).

`AM_CPU_OPCODE_SUB_B_PCDI_DN_MASK = 0xF1FF`, `MATCH = 0x903A`.
`AM_CPU_OPCODE_SUB_W_PCDI_DN_MASK = 0xF1FF`, `MATCH = 0x907A`.

Followed by one 16-bit displacement extension word at `pc+2`, exactly
as R0117's own `.L` form.

## Execution (byte shown; word identical with 16-bit width)

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend(ext_word)

base = pc + 2                      (the address of the extension word ITSELF)
address = base + displacement

b = Memory8[address]               (fallible read #2)
a = D[Dn] & 0xFF
byte_result = a - b
D[Dn] = (D[Dn] & 0xFFFFFF00) | byte_result
N/Z/V/C/X computed exactly as R0014's own SUB.B/W formula
pc += 4
```

No `read_address_register` call at either size: the base is
`cpu->pc + 2`, identical to R0117's own `.L` finding.

## No write direction

Unchanged from R0117's own finding, re-confirmed here for both narrow
sizes via the cached Musashi source's general `sub 8/16 er .`
catch-all rows (source-only, no write-direction counterpart exists).

## Failure mode

Two fallible operations per size, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read (narrow width).

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

Same reason as R0117's own `.L` finding — there is no An/Dn register
operand of any kind, the base is the program counter itself.
