# AND.L (d16,An),Dn — Semantics

## Encoding

```
1100 DDD 010 101 AAA
```

Same shape as AND.L (An),Dn (`MATCH = 0xC090`), only the ea-mode field
(bits 5-3) changes from `010` (Address Register Indirect) to `101`
(Displacement) — the `+0x18` ea-mode step. `AM_CPU_OPCODE_AND_L_DI_DN_MASK
= 0xF1F8`, `MATCH = 0xC0A8`.

## Execution

```
ext_word = Memory16[pc+2]           (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
base = An
address = base + displacement
b = Memory32[address]               (fallible operation #2)
a = D[Dn]
result = a & b
D[Dn] = result
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## Extension-word-first ordering, AND's own FIRST mechanism with one

Confirmed by direct inspection of ADD's own `handle_add_l_di_dn`: the
16-bit displacement extension word is read FIRST, at `pc+2`, and
sign-extended to 32 bits BEFORE being added to the base address
register. The effective-address read happens only after the extension
word read succeeds. If EITHER read fails, `pc` is NOT advanced and no
state commits — nothing partial is left behind even though the
extension word may have already been successfully read.

## No A7 exception

Displacement has no auto-modify side effect on the base address
register, at any mnemonic — re-confirmed for AND, same as every prior
mnemonic's own finding at this mechanism (MOVE's own R0037, ADD's own
R0069, SUB's own R0099, CMP's own R0130).

## CCR reused unchanged from AND.L (An),Dn (R0144)

N/Z data-dependent, V/C unconditionally cleared, X never touched.
