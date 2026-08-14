# ADD.B/W #imm,Dn — Semantics

## Encoding

```
ADD.B #imm,Dn: 1101 DDD 000 111 100
ADD.W #imm,Dn: 1101 DDD 001 111 100
```

Same shape as R0085's own `.L` form, only the opmode field (bits 8-6)
changes: `000` (byte), `001` (word), versus `.L`'s own `010`.

`AM_CPU_OPCODE_ADD_B_IMM_DN_MASK = 0xF1FF`, `MATCH = 0xD03C`.
`AM_CPU_OPCODE_ADD_W_IMM_DN_MASK = 0xF1FF`, `MATCH = 0xD07C`.

Both derived from R0085's own `0xD0BC` via the established
`0x40`-per-opmode-step arithmetic (subtracting `0x80` for byte,
`0x40` for word).

## Operand fetch

No effective address, same as R0085's own `.L` form.

**Byte form**: the operand is fetched via `am_memory_read16` at
`cpu->pc + 2` (a FULL 16-bit read), then masked to its own low 8
bits. This is reused directly from MOVE's own R0058 finding
(Musashi's own `m68ki_read_imm_8()` is defined as
`MASK_OUT_ABOVE_8(m68ki_read_imm_16())`) — real MC68000 hardware
always fetches extension words at full 16-bit width, never as a
standalone byte.

**Word form**: `am_memory_read16` reads the full 16-bit value
directly — no adjustment needed.

## Execution

```
a = D[Dn] (narrowed to the operand's own size)
b = imm (byte: low 8 bits of the 16-bit extension word; word: the
    full 16-bit extension word)
result = a + b (narrow-width addition)
D[Dn] = (D[Dn] with its own low byte/word replaced by result)
N/Z/V/C/X computed at the narrow width, same formula as ADD.B/W
(An),Dn (R0060)
pc += 4 (both sizes: opcode word + one 16-bit immediate extension
    word)
```

## Failure mode

The single fallible operation, at each size, is the `am_memory_read16`
call at `cpu->pc + 2`. On failure, `cpu` is left completely unchanged.
There is no separate "effective address read failure" category.

## No write direction

Same reasoning as R0085's own `.L` form: an immediate value has no
address to write back to.

## Register independence

No register operand of any role, same as R0085's own `.L` form.
