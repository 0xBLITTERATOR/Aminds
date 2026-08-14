# SUB.L Dn,(An) — Semantics

## Encoding

```
1001 SSS 110 010 AAA
```

- Bits 15-12 (`1001`): SUB opcode class.
- Bits 11-9 (`SSS`): source data register `Dn`.
- Bits 8-6 (`110`): opmode — long-sized register-to-effective-address
  direction (`re`).
- Bits 5-3 (`010`): effective-address mode field — mode 010, Address
  Register Indirect.
- Bits 2-0 (`AAA`): destination address register `An`.

`AM_CPU_OPCODE_SUB_L_DN_AI_MASK = 0xF1F8`, `MATCH = 0x9190`.

## Execution — read-modify-write

Confirmed via the cached Musashi source
(`M68KMAKE_OP(sub, 32, re, .)`):

```
address = An
src = D[Dn]
dst = Memory[address]   (the OLD value)
result = dst - src
Memory[address] = result
N = result < 0
Z = result == 0
V = signed overflow of dst - src
C = unsigned borrow of dst - src (dst < src)
X = C
pc += 2
```

`Dn` (the source) is never modified — pure source, the opposite role
from `SUB.L (An),Dn` (R0087) where `Dn` was both operand and result.

Reuses SUB.L Dn,Dn's own R0011 CCR formula unchanged, with operand
roles swapped relative to R0087 (here, `Dn` is the subtrahend `src`,
the Memory read is `dst`).

## Failure modes

TWO fallible Memory operations at the SAME address: the destination
read, then the destination write. In this project's own flat Memory
model, read and write share one address and one bounds check, so a
successful destination read guarantees a successful destination
write — documented explicitly (not silently assumed), mirroring ADD's
own R0060 finding for this identical ea-mode.

## Register aliasing

`An` may be A7; `read_address_register` resolves A7 to `usp` in user
mode and `ssp` in supervisor mode, unchanged from every prior reuse of
this helper.
