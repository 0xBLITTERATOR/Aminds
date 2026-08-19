# AND.L Dn,(d8,An,Xn) — Semantics

## Encoding

```
1100 DDD 110 110 AAA
```

Same shape as AND.L (d8,An,Xn),Dn (`MATCH = 0xC0B0`), only the opmode
field (bits 8-6) changes from `010` (read) to `110` (write) — the
established `+0x100` write-opmode step. `AM_CPU_OPCODE_AND_L_DN_IX_MASK
= 0xF1F8`, `MATCH = 0xC1B0`.

## Execution

```
ext_word = Memory16[pc+2]           (fallible operation #1)
index_value = (index is An) ? An : Dn
if index size == word: index_value = sign_extend_16_to_32(index_value)
base = An (destination, from bits 2-0)
address = base + index_value + sign_extend_8_to_32(disp8)
a = D[Dn]
b = Memory32[address]               (fallible operation #2)
result = a & b
Memory32[address] = result          (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## Extension-word-first read-modify-write ordering

Combines R0157's own `.L`-size three-fallible-operation shape with
R0160's own brief-extension-word index-decode formula, confirmed by
direct inspection of ADD's own `handle_add_l_dn_ix`: the extension
word is read FIRST, the effective address is computed, THEN the
destination is read and written at that same address.

## Shared bounds check

Reused from R0145's/R0147's/R0149's/R0151's/R0153's/R0155's/R0157's/
R0159's own equivalent finding — a genuinely separate write-only
failure case does not exist.

## A7 aliasing

NOT APPLICABLE to the base role (no auto-modify side effect).
APPLICABLE to the index role, re-confirmed independently for the WRITE
direction too — not merely assumed to transfer from R0160's own READ-
direction finding.

## CCR reused unchanged from AND.L Dn,(An)'s own R0145 write-direction formula

N/Z data-dependent, V/C unconditionally cleared, X never touched.
