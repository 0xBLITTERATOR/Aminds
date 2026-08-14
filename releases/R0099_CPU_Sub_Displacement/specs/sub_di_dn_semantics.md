# SUB.L (d16,An),Dn — Semantics

## Encoding

```
1001 DDD 010 101 AAA
```

Same shape as R0087's own plain-indirect form, only the effective-
address mode field (bits 5-3) changes: `101` (Displacement), versus
`010` (plain indirect, R0087).

`AM_CPU_OPCODE_SUB_L_DI_DN_MASK = 0xF1F8`, `MATCH = 0x90A8`.

Followed by one 16-bit signed displacement extension word at `pc+2`.

## Execution

```
ext_word = Memory16[pc + 2]        (fallible read #1)
displacement = sign_extend(ext_word)
base = An
address = base + displacement
b = Memory32[address]              (fallible read #2)
a = D[Dn]
result = a - b
D[Dn] = result
N/Z/V/C/X computed exactly as R0087's own plain-indirect finding
pc += 4
```

Reuses MOVE's own R0037 Displacement address-computation machinery
(`read_address_register` plus a 16-bit extension-word read and
sign-extension) unchanged — the same "reuse across mnemonic boundary"
pattern already confirmed at ADD's own R0069.

## Failure mode

Two fallible operations, in order:

1. The extension-word read at `pc+2`.
2. The effective-address read.

On EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
advanced, even if the extension word was already read successfully —
nothing commits until BOTH reads succeed.

## No A7 exception

Displacement addressing has no auto-modify side effect at all —
neither the postincrement (R0094) nor the predecrement (R0098) A7
exception applies here.
