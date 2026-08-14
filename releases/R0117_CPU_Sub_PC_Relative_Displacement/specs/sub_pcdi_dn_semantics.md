# SUB.L (d16,PC),Dn — Semantics

## Encoding

```
1001 DDD 010 111 010
```

Same shape as R0109's own Absolute Short/R0113's own Absolute Long
read forms, only the sub-mode field (bits 2-0) changes: `010`
(PC-relative displacement) vs `000` (Absolute Short) / `001`
(Absolute Long).

`AM_CPU_OPCODE_SUB_L_PCDI_DN_MASK = 0xF1FF`, `MATCH = 0x90BA`.

Followed by one 16-bit displacement extension word at `pc+2`.

## Execution

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend(ext_word)

base = pc + 2                      (the address of the extension word ITSELF)
address = base + displacement

b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 4
```

No `read_address_register` call at all: the base is `cpu->pc + 2`, not
any entry in `cpu->d[]`/`cpu->a[]` — a genuinely new register role for
SUB, reused directly from ADD's own R0081/MOVE's own R0053 finding.

## No write direction

Real MC68000 hardware does not permit PC-relative addressing modes as
a destination `<ea>` for ANY instruction. Independently re-confirmed
for SUB via direct inspection of the cached Musashi source: the `sub
32 re .` row's own allowed-ea legend (`A+-DXWL...`) omits the
lowercase `d`/`x`/`I` letters present in the read-direction row's own
legend (`A+-DXWLdxI`).

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced.

## A7 aliasing: not applicable

For a different reason than Absolute Short/Long — there is no An/Dn
register operand of any kind, the base is the program counter itself.
