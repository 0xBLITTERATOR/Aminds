# R0305 — DIVU.W/DIVS.W `<ea>` Source Forms Semantics

## Encoding

Base (`Dy,Dx`, R0304): `DIVU.W = 0x80C0`, `DIVS.W = 0x81C0`, both
MASK `0xF1F8`.

Each new submode's own MATCH is derived from the base by the
identical rule MULU's/MULS's own R0303 doc comment established:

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

| Form | DIVU.W | DIVS.W | MASK |
|---|---|---|---|
| AI | `0x80D0` | `0x81D0` | `0xF1F8` |
| PI | `0x80D8` | `0x81D8` | `0xF1F8` |
| PD | `0x80E0` | `0x81E0` | `0xF1F8` |
| DI | `0x80E8` | `0x81E8` | `0xF1F8` |
| IX | `0x80F0` | `0x81F0` | `0xF1F8` |
| AW | `0x80F8` | `0x81F8` | `0xF1FF` |
| AL | `0x80F9` | `0x81F9` | `0xF1FF` |
| PCDI | `0x80FA` | `0x81FA` | `0xF1FF` |
| PCIX | `0x80FB` | `0x81FB` | `0xF1FF` |
| IMM | `0x80FC` | `0x81FC` | `0xF1FF` |

Verified against known real-hardware values before implementation:
`DIVU.W (A0),D0 = 0x80D0`, `DIVU.W #imm,D0 = 0x80FC`, `DIVS.W
#imm,D0 = 0x81FC` — all match this derivation exactly.

An-direct (mode `001`) is permanently EXCLUDED from both mnemonics'
own legal source set — no MASK/MATCH pair is defined for it, and this
slot (`0x80C8`) now serves as this codebase's own "legally-defined-
but-undecoded" canary opcode, architecturally guaranteed to remain
unclaimed forever.

## Semantics

Identical to R0304's own `Dy,Dx` form in every respect except the
source operand's own addressing-mode computation: the destination
register (`Dx`, bits 11-9) is unaffected in field position, and the
divide-and-flags logic (the trap-vs-abort mechanism, N/Z from the
16-bit quotient's own bit 15/zero, V/C per outcome, X unaffected) is
supplied by R0304's own shared helpers, `divu_w_finish`/`divs_w_
finish`, called unchanged by all twenty new handlers.

Each of the twenty new handlers computes its own addressing-mode
effective address (reusing `read_address_register`/
`write_address_register` unchanged, the same primitives every prior
addressing-mode extension in this codebase has used), reads the
16-bit divisor word via `am_memory_read16`, and calls the appropriate
`*_finish` helper with the already-read word and the mode's own
correct next-`pc` value — the SAME `pc_after_operand` argument shape
`chk_check_bounds` (R0299) and `mulu_w_finish`/`muls_w_finish`
(R0303) already established, letting the trap path and the overflow-
abort path both resolve `pc` correctly regardless of which addressing
mode supplied the divisor.

## A Memory-Sourced Zero Divisor Still Traps Correctly

Unlike R0304's own `Dy,Dx` form (where the divisor is always a
register's own already-resident value), the ten new `<ea>` forms read
the divisor from Memory. A dedicated test confirms the zero-divide
trap fires correctly even when the zero value itself was just read
from Memory rather than sitting in a register from the start — the
trap check inside `divu_w_finish`/`divs_w_finish` operates on the
already-read 16-bit word regardless of its own origin, so no new
logic was needed, but this was verified explicitly rather than
assumed.

## Failure Behavior

On any Memory read failure (source word, extension word, or address
word), the handler returns the failing status immediately and `cpu`
is left completely unmodified — no partial state change, matching
every prior addressing-mode handler's own established discipline.

## PC Advancement

Identical to CHK's and MULU's/MULS's own per-submode amounts: `+2`
for AI/PI/PD (no extension word), `+4` for DI/IX/AW/PCDI/PCIX/IMM
(one extension word), `+6` for AL (two extension words / one 32-bit
address).
