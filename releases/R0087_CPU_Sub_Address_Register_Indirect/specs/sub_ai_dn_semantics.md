# SUB.L (An),Dn — Semantics

## Encoding

```
1001 DDD 010 010 AAA
```

- Bits 15-12 (`1001`): SUB opcode class.
- Bits 11-9 (`DDD`): destination data register `Dn`.
- Bits 8-6 (`010`): opmode — long-sized register-direction (`er`),
  identical opmode-to-direction assignment as ADD.
- Bits 5-3 (`010`): effective-address mode field — mode 010, Address
  Register Indirect.
- Bits 2-0 (`AAA`): source address register `An`.

`AM_CPU_OPCODE_SUB_L_AI_DN_MASK = 0xF1F8`, `MATCH = 0x9090`.

## Operand fetch

The effective address is the value held in `An` directly (no
displacement, no sign-extension, no index). A single
`am_memory_read32(memory, read_address_register(cpu, reg_src_an), &b)`
call reads the 32-bit source value — reusing MOVE's own R0025 address-
computation machinery unchanged.

## Execution

```
a = D[Dn]
b = Memory[An]
result = a - b
D[Dn] = result
N = result < 0
Z = result == 0
V = signed overflow of a - b
C = unsigned borrow of a - b (a < b)
X = C
pc += 2
```

Reuses SUB.L Dn,Dn's own R0011 CCR formula unchanged.

## Failure mode

The single fallible operation is the source read
(`am_memory_read32` at the address held in `An`). On failure, `cpu` is
left completely unchanged.

## Write direction (not this Release's own scope)

Confirmed via direct inspection of the cached Musashi source
(`M68KMAKE_OP(sub, 32, re, .)`): SUB's own write direction is
read-modify-write, `<ea> = <ea> - Dn`. This informs (but is not
implemented by) this Release — a future Release will add
`SUB.L Dn,(An)`.

## Register aliasing

`An` may be A7; `read_address_register` resolves A7 to `usp` in user
mode and `ssp` in supervisor mode, unchanged from every prior reuse of
this helper.
