# R0308 — MOVEM.L Semantics

## Encoding

Every `.L` form's own MATCH is its `.W` sibling's own MATCH (R0306/
R0307) plus `0x40` (bit 6, the size bit):

| Form | Direction | `.W` MATCH | `.L` MATCH | MASK |
|---|---|---|---|---|
| AI | ER (read) | `0x4C90` | `0x4CD0` | `0xFFF8` |
| PI | ER | `0x4C98` | `0x4CD8` | `0xFFF8` |
| DI | ER | `0x4CA8` | `0x4CE8` | `0xFFF8` |
| IX | ER | `0x4CB0` | `0x4CF0` | `0xFFF8` |
| AW | ER | `0x4CB8` | `0x4CF8` | `0xFFFF` |
| AL | ER | `0x4CB9` | `0x4CF9` | `0xFFFF` |
| PCDI | ER | `0x4CBA` | `0x4CFA` | `0xFFFF` |
| PCIX | ER | `0x4CBB` | `0x4CFB` | `0xFFFF` |
| AI | RE (write) | `0x4890` | `0x48D0` | `0xFFF8` |
| PD | RE | `0x48A0` | `0x48E0` | `0xFFF8` |
| DI | RE | `0x48A8` | `0x48E8` | `0xFFF8` |
| IX | RE | `0x48B0` | `0x48F0` | `0xFFF8` |
| AW | RE | `0x48B8` | `0x48F8` | `0xFFFF` |
| AL | RE | `0x48B9` | `0x48F9` | `0xFFFF` |

`+0x40` re-verified against Musashi's own compact table for the
general-base rows before trusting the substitution: `movem 32 re .` =
`0x48C0` (`0x4880` word-size base `+0x40`), `movem 32 er .` = `0x4CC0`
(`0x4C80` word-size base `+0x40`), both exact matches. `MOVEM.L
register-list,-(An)` at register 7 (`0x48E0 | 7 = 0x48E7`) is the
well-known real-world "save all registers" constant.

## Semantics

Identical to R0306's/R0307's own word-size mechanism in every
respect (register-list bit order, ascending vs. reversed, the two-
extension-word ordering, the disclosed non-atomic failure policy,
zero CCR effect) except the per-register transfer width (32 bits,
`am_memory_read32`/`am_memory_write32`, `+4` per register instead of
`+2`), with ONE genuinely distinct quirk:

```
Every ascending-order form (read direction in full; write direction's
own AI/DI/IX/AW/AL):
    <same loop as R0306/R0307, but +4 per register and a single
     am_memory_read32/am_memory_write32 call per register, no
     truncation/extension needed - already the full 32-bit width>

Write direction's own PD form:
    for i in 0..15:
        if register_list bit i is set:
            ea -= 4
            reg_index = 15 - i
            value = read_register(reg_index)
            write16(ea+2, low_word(value))    # LOW word FIRST
            write16(ea,   high_word(value))   # HIGH word SECOND
    An = ea   # committed only after the full loop succeeds
```

## Predecrement's Own Split-Word Write, Preserved Exactly

Confirmed directly against Musashi's own `movem, 32, re, pd` handler:
the write is NOT a single `am_memory_write32` call. The LOW word is
written FIRST, at `ea+2`; the HIGH word is written SECOND, at `ea` —
the opposite of address order. This is preserved deliberately, not
simplified, because it changes the OBSERVABLE partial-failure state
under this codebase's own disclosed non-atomic policy: if the SECOND
write (the high word, at the lower address) fails, the LOW word at
`ea+2` was already committed. A dedicated test proves this ordering
directly: an invalid boundary is placed at exactly the low word's own
address while the high word's own address remains independently
valid, and the test confirms the high word's own slot was never
touched — the write genuinely attempts the low word first and fails
before ever reaching the high word.

## Register Accessor Reuse

`movem_w_read_register` (R0307) already returns the full 32-bit
register value regardless of transfer width, so it is reused
UNCHANGED for the write direction's own source read at both sizes. A
new `movem_l_write_register` was added for the read direction's own
destination write, mirroring `movem_w_write_register` but WITHOUT
sign-extension (the value read from Memory is already the full 32-bit
width).

## CCR and the Non-Atomic Failure Policy

Both identical to R0306's/R0307's own findings: MOVEM never touches
any CCR bit, and a Memory access failure partway through the transfer
loop does not roll back operations already committed. `pc` and the
addressing register's own postincrement/predecrement update remain
the two exceptions kept fully atomic.
