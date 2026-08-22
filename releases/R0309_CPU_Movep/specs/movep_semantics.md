# R0309 — MOVEP.W/.L Semantics

## Encoding

Fixed top nibble `0000`, `Dx` in bits 11-9, a fixed marker bit at bit
8, a 2-bit opmode field at bits 7-6, fixed `001` at bits 5-3, `Ay` in
bits 2-0. MASK `0xF1F8` for all four forms.

| Form | Opmode (bits 7-6) | MATCH |
|---|---|---|
| `.W`, read (memory→register) | `00` | `0x0108` |
| `.L`, read | `01` | `0x0148` |
| `.W`, write (register→memory) | `10` | `0x0188` |
| `.L`, write | `11` | `0x01C8` |

Derived programmatically, bit-by-bit, from Musashi's own compact
opcode table strings, then re-verified by hand.

## Addressing

MOVEP always uses exactly ONE addressing mode: `(d16,Ay)`, the
Address Register Indirect with Displacement mechanism already proven
many times over in this codebase (R0037 and every DI-form handler
since). No new addressing-mode mechanism is introduced. `pc` always
advances by `+4` for both sizes (opcode word + one 16-bit displacement
extension word) — there is no register-list mask, unlike MOVEM, so no
second extension word exists at any point.

## Semantics — Byte-Interleaved Transfer

```
MOVEP.W (d16,Ay),Dx (read):
    ea = Ay + sign_extend(displacement)
    byte_hi = read8(ea)
    byte_lo = read8(ea + 2)
    Dx = (Dx & 0xFFFF0000) | (byte_hi << 8) | byte_lo    # upper word PRESERVED

MOVEP.L (d16,Ay),Dx (read):
    ea = Ay + sign_extend(displacement)
    byte0 = read8(ea)       # most significant
    byte1 = read8(ea + 2)
    byte2 = read8(ea + 4)
    byte3 = read8(ea + 6)   # least significant
    Dx = (byte0 << 24) | (byte1 << 16) | (byte2 << 8) | byte3   # ENTIRE register replaced

MOVEP.W Dx,(d16,Ay) (write):
    ea = Ay + sign_extend(displacement)
    write8(ea,     high_byte(low_word(Dx)))   # written FIRST
    write8(ea + 2, low_byte(low_word(Dx)))    # written SECOND

MOVEP.L Dx,(d16,Ay) (write):
    ea = Ay + sign_extend(displacement)
    write8(ea,     byte 31-24 of Dx)   # written FIRST
    write8(ea + 2, byte 23-16 of Dx)
    write8(ea + 4, byte 15-8  of Dx)
    write8(ea + 6, byte  7-0  of Dx)   # written LAST
```

Confirmed byte-for-byte against Musashi's own `movep, .., re/er, .`
handlers, not assumed from the word-size shape.

## Partial-Register Write Asymmetry Between Sizes

The read direction's own `.W` form PRESERVES the destination
register's own upper word — a genuine partial-register write, matching
MOVE.W's own R0009 "only the affected width changes" idiom. The `.L`
form REPLACES the entire register, since all 32 bits are supplied by
the four transferred bytes. This asymmetry is deliberate and matches
real MC68000 hardware exactly — not an inconsistency to reconcile.

## The First Standalone `am_memory_write8` Caller

Every prior byte-sized write handler in this codebase wrote a byte as
part of a wider partial-width register update
(`cpu->d[reg] = (cpu->d[reg] & mask) | byte`) — never a standalone
byte-granular MEMORY write. MOVEP's own write-direction handlers are
the first to call `am_memory_write8` directly, since each byte of the
register genuinely occupies its own separate, non-contiguous Memory
location.

## CCR and the Non-Atomic Failure Policy

MOVEP never touches any CCR bit (no flag-related code appears
anywhere in Musashi's own handlers), matching MOVE's/MOVEM's own
"pure data transfer" posture. The disclosed non-atomic mid-instruction
failure policy (R0306's own established choice for MOVEM) applies
identically here: a Memory access failure on a later byte does not
roll back bytes already transferred earlier in the same instruction.
`pc` remains the one exception kept fully atomic — advanced only on
full success.
