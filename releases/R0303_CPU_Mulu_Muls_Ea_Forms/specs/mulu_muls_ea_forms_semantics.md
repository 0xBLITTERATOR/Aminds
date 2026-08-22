# R0303 — MULU.W/MULS.W `<ea>` Source Forms Semantics

## Encoding

Base (`Dy,Dx`, R0302): `MULU.W = 0xC0C0`, `MULS.W = 0xC1C0`, both
MASK `0xF1F8`.

Each new submode's own MATCH is derived from the base by substituting
the mode/register field in the opcode's own low six bits, the
identical rule CHK's own R0299 doc comment established:

```
AI   (mode 010): base + 0x10
PI   (mode 011): base + 0x18
PD   (mode 100): base + 0x20
DI   (mode 101): base + 0x28
IX   (mode 110): base + 0x30
mode 111 base:   base + 0x38
    AW:   +0
    AL:   +1
    PCDI: +2
    PCIX: +3
    IMM:  +4
```

| Form | MULU.W | MULS.W | MASK |
|---|---|---|---|
| AI | `0xC0D0` | `0xC1D0` | `0xF1F8` |
| PI | `0xC0D8` | `0xC1D8` | `0xF1F8` |
| PD | `0xC0E0` | `0xC1E0` | `0xF1F8` |
| DI | `0xC0E8` | `0xC1E8` | `0xF1F8` |
| IX | `0xC0F0` | `0xC1F0` | `0xF1F8` |
| AW | `0xC0F8` | `0xC1F8` | `0xF1FF` |
| AL | `0xC0F9` | `0xC1F9` | `0xF1FF` |
| PCDI | `0xC0FA` | `0xC1FA` | `0xF1FF` |
| PCIX | `0xC0FB` | `0xC1FB` | `0xF1FF` |
| IMM | `0xC0FC` | `0xC1FC` | `0xF1FF` |

Verified against known real-hardware values before implementation:
`MULU.W (A0),D0 = 0xC0D0`, `MULU.W #imm,D0 = 0xC0FC`, `MULS.W
#imm,D0 = 0xC1FC` — all match this derivation exactly.

An-direct (mode `001`) is permanently EXCLUDED from both mnemonics'
own legal source set — no MASK/MATCH pair is defined for it, matching
CHK's own posture for its own bounds operand (an address register's
own contents are not a valid data value).

## Semantics

Identical to R0302's own `Dy,Dx` form in every respect except the
source operand's own addressing-mode computation: the destination
register (`Dx`, bits 11-9) is unaffected in field position, and the
multiply-and-flags logic (16x16-to-32 width-widening product, N/Z
from the full 32-bit result, V/C unconditionally cleared, X
unaffected) is factored into two shared helpers:

```
mulu_w_finish(cpu, reg_dst, source_word, next_pc):
    a = (uint32)(low word of Dx)
    b = (uint32)source_word          # zero-extended
    Dx = a * b
    N = result bit 31; Z = result == 0
    V = 0; C = 0
    pc = next_pc

muls_w_finish(cpu, reg_dst, source_word, next_pc):
    a = (int32)(int16)(low word of Dx)
    b = (int32)(int16)source_word    # sign-extended
    Dx = (uint32)(a * b)
    N = result bit 31; Z = result == 0
    V = 0; C = 0
    pc = next_pc
```

Each of the twenty new handlers computes its own addressing-mode
effective address (reusing `read_address_register`/
`write_address_register` unchanged, the same primitives every prior
addressing-mode extension in this codebase has used), reads the
16-bit source word via `am_memory_read16`, and calls the appropriate
`*_finish` helper with the already-read word and the mode's own
correct next-`pc` value.

## Failure Behavior

On any Memory read failure (source word, extension word, or address
word), the handler returns the failing status immediately and `cpu`
is left completely unmodified — no partial state change, matching
every prior addressing-mode handler's own established discipline.

## PC Advancement

Identical to CHK's own per-submode amounts: `+2` for AI/PI/PD (no
extension word), `+4` for DI/IX/AW/PCDI/PCIX/IMM (one extension
word), `+6` for AL (two extension words / one 32-bit address).
