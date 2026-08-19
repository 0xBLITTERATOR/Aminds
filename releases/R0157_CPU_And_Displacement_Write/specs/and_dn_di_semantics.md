# AND.L Dn,(d16,An) — Semantics

## Encoding

```
1100 DDD 110 101 AAA
```

Same shape as AND.L (d16,An),Dn (`MATCH = 0xC0A8`), only the opmode
field (bits 8-6) changes from `010` (read) to `110` (write) — the
established `+0x100` write-opmode step. `AM_CPU_OPCODE_AND_L_DN_DI_MASK
= 0xF1F8`, `MATCH = 0xC1A8`.

## Execution

```
ext_word = Memory16[pc+2]           (fallible operation #1)
displacement = sign_extend_16_to_32(ext_word)
base = An
address = base + displacement
a = D[Dn]
b = Memory32[address]               (fallible operation #2)
result = a & b
Memory32[address] = result          (fallible operation #3, SAME address)
N/Z set from result; V/C unconditionally cleared; X NEVER touched
pc += 4
```

## Extension-word-first read-modify-write ordering

Confirmed by direct inspection of ADD's own `handle_add_l_dn_di`: the
extension word is read FIRST, the effective address is computed, THEN
the destination is read and written at that same address. THREE
fallible Memory operations total — a genuinely new count for AND, since
every prior mechanism's own write direction (Address Register
Indirect, Postincrement, Predecrement) had exactly two. On ANY
failure, `cpu` is completely unmodified and `pc` is NOT advanced, even
if the extension word had already been successfully read.

## Shared bounds check

Since the destination read and write happen at the identical address,
a genuinely separate write-only failure case does not exist — reused
from R0145's/R0147's/R0149's/R0151's/R0153's/R0155's own equivalent
finding.

## No A7 exception

Displacement has no auto-modify side effect, re-confirmed for the
write direction too.

## CCR reused unchanged from AND.L Dn,(An)'s own R0145 write-direction formula

N/Z data-dependent, V/C unconditionally cleared, X never touched.
