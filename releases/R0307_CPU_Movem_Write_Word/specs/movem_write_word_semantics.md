# R0307 — MOVEM.W Write-Direction Semantics

## Encoding

Fixed 10-bit prefix `0100100010` (bits 15-6, direction bit at
position 10 clear — `0` for write, vs `1` for read, the one bit
distinguishing the two directions' own otherwise-identical prefix
shape) plus the standard 6-bit `<ea>` field. General base (mode
`000`): `0x4880` — the EXACT SAME bit pattern as EXT.W's own real
opcode (`0x4880`-`0x4887`, R0007), confirmed by direct computation.

`mode << 3` substitution:

| Form | MATCH | MASK |
|---|---|---|
| AI (mode 010) | `0x4890` | `0xFFF8` |
| PD (mode 100) | `0x48A0` | `0xFFF8` |
| DI (mode 101) | `0x48A8` | `0xFFF8` |
| IX (mode 110) | `0x48B0` | `0xFFF8` |
| AW (mode 111, reg 000) | `0x48B8` | `0xFFFF` |
| AL (mode 111, reg 001) | `0x48B9` | `0xFFFF` |

`PD` verified byte-for-byte against Musashi's own explicit fixed-
pattern table row (`0100100010100...` = `0x48A0`).

`PI`, `PCDI`, `PCIX`, `IMM` are NOT defined for this direction —
confirmed via Musashi's own opcode table, which has no corresponding
`movem 16 re pi/pcdi/pcix` row.

## Semantics

```
MOVEM.W register-list,<ea> (AI/DI/IX/AW/AL, ascending order):
    register_list = read16(pc+2)
    ea = <compute per addressing mode, pc+4 for any ea-specific
          extension word>
    for i in 0..15:
        if register_list bit i is set:
            write16(ea, low_word(reg[i]))    # truncated, not sign-extended
            ea += 2
    pc = pc + <mode-specific total length>
    # N/Z/V/C/X: all unaffected

MOVEM.W register-list,-(An) (PD, REVERSED order):
    register_list = read16(pc+2)
    ea = An
    for i in 0..15:
        if register_list bit i is set:
            ea -= 2                          # decrement BEFORE the write
            reg_index = 15 - i                # REVERSED: bit 0 = A7, ..., bit 15 = D0
            write16(ea, low_word(reg[reg_index]))
    An = ea                                   # committed only after the full loop succeeds
    pc += 4
    # N/Z/V/C/X: all unaffected
```

Register index `i` (post-reversal for PD) maps: `0..7` → `D0..D7`,
`8..15` → `A0..A7` (via `read_address_register`, correctly resolving
the A7 alias).

## PC Advancement

`pc + 4` for AI/PD (register-list word only). `pc + 6` for DI/IX/AW
(register-list word plus one ea-specific extension word). `pc + 8`
for AL (register-list word plus a 4-byte absolute address).

## Predecrement's Own Two Genuinely Distinct Properties

1. **Reversed bit order**: bit `i` maps to register index `15 - i`,
   the exact opposite of every other MOVEM form (ascending: bit `i` →
   register `i`). Confirmed directly against Musashi's own
   `REG_DA[15-i]` indexing.
2. **Decrement-before-write**: the address decrements by 2 BEFORE
   each write, not after — the mirror image of postincrement's own
   access-before-increment order every earlier addressing-mode
   extension in this codebase already established for single-operand
   instructions, now applied for the first time inside a
   multi-register transfer loop.

## The Addressing-Register-In-Its-Own-List Case

If the addressing register itself is included in predecrement's own
register list, the value written is its own ORIGINAL (pre-
instruction) value — NOT any value reflecting a partial decrement
from earlier in the same loop. This falls out naturally from this
implementation's own structure (the register file is read directly
each iteration via `movem_w_read_register`; only a LOCAL `ea` variable
tracks the running address during the loop; the real address register
is committed via `write_address_register` only after the entire loop
completes) — no special-case code was needed, and this was verified
directly against Musashi's own identical code structure (`AY` read
into a local variable once before the loop; `REG_DA[15-i]` reads the
untouched register file each iteration; `AY = ea;` committed only
after the loop).

## CCR and the Non-Atomic Failure Policy

Both identical to R0306's own read direction: MOVEM never touches any
CCR bit, and a Memory write failure partway through the transfer loop
does NOT roll back writes already committed — matching real MC68000
hardware's own non-atomic per-register behavior. `pc` and
predecrement's own `An` update remain the two exceptions kept fully
atomic (committed only on full success).
