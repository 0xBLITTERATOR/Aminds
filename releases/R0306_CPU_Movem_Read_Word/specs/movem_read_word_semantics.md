# R0306 — MOVEM.W Read-Direction Semantics

## Encoding

Fixed 10-bit prefix `0100110010` (bits 15-6), plus the standard 6-bit
`<ea>` field (bits 5-0). General base (mode `000`, NOT a legal MOVEM
opcode — permanently claimed by EXT.W, R0007): `0x4C80`.

`mode << 3` substitution applied to the general base:

| Form | MATCH | MASK |
|---|---|---|
| AI (mode 010) | `0x4C90` | `0xFFF8` |
| PI (mode 011) | `0x4C98` | `0xFFF8` |
| DI (mode 101) | `0x4CA8` | `0xFFF8` |
| IX (mode 110) | `0x4CB0` | `0xFFF8` |
| AW (mode 111, reg 000) | `0x4CB8` | `0xFFFF` |
| AL (mode 111, reg 001) | `0x4CB9` | `0xFFFF` |
| PCDI (mode 111, reg 010) | `0x4CBA` | `0xFFFF` |
| PCIX (mode 111, reg 011) | `0x4CBB` | `0xFFFF` |

`PCDI`/`PCIX` verified byte-for-byte against Musashi's own explicit
fixed-pattern table rows (`0100110010111010` = `0x4CBA`,
`0100110010111011` = `0x4CBB`) before the general derivation rule was
trusted for the rest.

PD (predecrement) is NOT defined for this direction — confirmed
directly via Musashi's own opcode table, which has no `movem 16 er
pd` row at all (only `movem 16 re pd`, the write direction). An-direct
(mode `001`) and Dn-direct (mode `000`) are both outside MOVEM's own
legal `<ea>` set for entirely structural reasons — a register-list
transfer's own destination must be a genuine memory location.

## Semantics

```
MOVEM.W <ea>,register-list:
    register_list = read16(pc+2)          # the FIRST extension word
    ea = <compute per addressing mode, using pc+4 for any ea-specific
          extension word - NOT pc+2, which the register-list word
          already occupies>
    for i in 0..15:
        if register_list bit i is set:
            word = read16(ea)
            if word bit 15 set: reg[i] = sign_extend_32(word)
            else:                reg[i] = zero_extend_32(word)
            ea += 2
    if PI form: An = ea   # committed only after the full loop succeeds
    pc = pc + <mode-specific total length>
    # N/Z/V/C/X: all unaffected
```

Register index `i` maps: `0..7` → `D0..D7`, `8..15` → `A0..A7` (via
`write_address_register`, correctly resolving the A7 alias). Verified
directly against Musashi's own `REG_DA[0..7]` = D0-D7, `REG_DA[8..15]`
= A0-A7 indexing.

## PC Advancement

`pc + 4` for AI/PI (register-list word only, no ea-specific
extension word). `pc + 6` for DI/IX/AW/PCDI/PCIX (register-list word
plus one ea-specific extension word). `pc + 8` for AL (register-list
word plus a 4-byte absolute address).

## PC-Relative Base for PCDI/PCIX

`pc + 4` — the address of the ea's own displacement/brief extension
word, NOT `pc + 2` (which is the register-list word's own address).
Verified directly against Musashi's own `m68ki_get_ea_pcdi`, which
captures `REG_PC` only after the register-list word has already been
read and Musashi's own internal PC advanced past it. This
generalizes, rather than contradicts, the "base = address of the
actual extension word being read" rule CHK's/MULU's/DIVU's own PCDI/
PCIX forms already established — those instructions had only ONE
extension word, so `pc+2` happened to satisfy both "immediately after
the opcode" and "the extension word's own address" simultaneously.

## The Non-Atomic Failure Policy

Every prior instruction in this codebase performs a fixed, small
number of fallible Memory operations and leaves `cpu` completely
unchanged on any failure. MOVEM can perform up to sixteen separate
fallible reads. On a failure at register `N` (`N > 0`), registers
`0..N-1` remain loaded with their own already-transferred values —
this Release's own deliberate, disclosed choice, matching real
MC68000 hardware's own non-atomic per-register behavior (a bus fault
partway through a real MOVEM does not roll back registers already
loaded). `pc` and PI's own `An` update are the two exceptions kept
fully atomic: both are committed only after the entire transfer
loop succeeds, matching Musashi's own `AY = ea;` placement after its
own loop rather than per-iteration.

## CCR

MOVEM never touches any CCR bit — `N`/`Z`/`V`/`C`/`X` are all
unconditionally unaffected, matching PEA's/LEA's own established
"pure data movement, zero flag effect" posture. Verified directly: a
transfer that loads a zero value does NOT set `Z`.
