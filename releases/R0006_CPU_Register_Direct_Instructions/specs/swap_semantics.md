# Technical Specification — SWAP Semantics
Release: R0006_CPU_Register_Direct_Instructions

## Objective
Define SWAP's documented MC68000 behavior — the ground truth this
Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

`0100 1000 01 000 rrr` — bits 15-6 fixed at `0100 1000 01` (`0x4840`
with register field zeroed), bits 2-0 select the register. Unlike
CLR/NOT, SWAP has **no size field**: it is architecturally a single
form, always operating on the full 32-bit register (there is no
"SWAP.B" or "SWAP.W").

SWAP shares its top byte (`0x48`) with EXT.W (`0x4880`) and EXT.L
(`0x48C0`, both deferred to a future Release — see the parent Release
Document, Section 2) — the three are discriminated by 2 bits.
`AM_CPU_OPCODE_SWAP_MASK` (`0xFFF8`) fixes those bits along with
everything else except the register field, so SWAP's table entry
cannot match EXT's opcodes even though EXT is not yet implemented;
`tests/machine/test_cpu_swap.c`'s `test_swap_does_not_misdecode_ext_opcodes`
proves this explicitly rather than assuming it.

**Confidence note**: same posture as `clr_semantics.md`/`not_semantics.md`
— CCR effect web-cross-checked; exact bit encoding is high-confidence
established knowledge, cross-checked internally against the
consistent bit-difference pattern between SWAP/EXT.W/EXT.L's known hex
values, not independently re-fetched from a single primary source
this session.

## Documented effect

Exchanges the two 16-bit halves of the destination data register:
bits 31-16 and bits 15-0 swap places.

## Condition codes

- **N** — set if the resulting (post-swap) 32-bit value's bit 31 is
  set, clear otherwise (data-dependent).
- **Z** — set if the resulting value is exactly 0, clear otherwise.
- **V** — always cleared.
- **C** — always cleared.
- **X** — not affected.

## Correctness property: SWAP is its own inverse

Applying SWAP twice to the same register returns it to its original
value — a cheap, meaningful correctness check beyond any single
worked example, verified by `test_swap_is_its_own_inverse`.

## No extension words

`pc` advances by exactly 2.
