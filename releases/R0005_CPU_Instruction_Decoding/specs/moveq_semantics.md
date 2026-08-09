# Technical Specification — MOVEQ Semantics
Release: R0005_CPU_Instruction_Decoding

## Objective
Define MOVEQ's documented MC68000 behavior — the ground truth this
Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

`0111 rrr0 dddddddd` — bits 15-12 fixed at `0111`; bits 11-9 (`rrr`)
select the destination data register D0-D7; bit 8 must be 0 for a
valid MOVEQ; bits 7-0 (`dddddddd`) are an 8-bit two's-complement
immediate. Source: Motorola MC68000 Family Programmer's Reference
Manual — Authorized Technical Ground Truth per Manifest Sec 4.3.1.
Cross-checked via web search against a published reference: `MOVEQ
#5,D5` assembles to `0x7A05` (`0111 1010 0000 0101`: 0111=MOVEQ,
101=D5, 0=fixed bit, 00000101=5), confirming the layout above.

## Bit 8 — a real hardware nuance

Within the `0111` top-nibble opcode space, only `bit8=0` forms are the
defined MOVEQ instruction. `bit8=1` forms in that same nibble range are
reserved/undefined on real MC68000 hardware.
`AM_CPU_OPCODE_MOVEQ_MASK` (`0xF100`) deliberately includes bit 8, so
an opcode like `0x7105` (bit8=1) does **not** match and correctly falls
through to `AM_ERROR_OPCODE_NOT_IMPLEMENTED` rather than being silently
mis-decoded as MOVEQ. `tests/machine/test_cpu_moveq.c`'s
`test_bit8_set_is_not_misdecoded_as_moveq` verifies this explicitly.

## Documented effect

Sign-extends the 8-bit immediate to 32 bits and writes it to the
selected data register. No other register, no memory location, is
touched.

## Condition codes

- **N** — set if the resulting 32-bit value's bit 31 is set (i.e. the
  sign-extended value is negative), clear otherwise.
- **Z** — set if the resulting value is exactly zero, clear otherwise.
- **V** — always cleared, unconditionally.
- **C** — always cleared, unconditionally.
- **X** — not affected (left exactly as it was before). No
  `AM_CPU_SR_X` constant exists in code yet (see
  `condition_code_register.md`); `handle_moveq` simply never
  references bit 4, which is the concrete reason this is safe.

## Execution time

**4 clock periods** — confirmed via web search against the same
published MC68000 instruction-execution-time table already used for
NOP's timing in R0004 (`nop_semantics.md`): the table's MOVEQ row
reads "moveq 4 - -" (4 cycles, no valid address-register or memory
destination). This matches NOP's timing exactly, consistent with both
being single-fetch, register-only instructions with no additional bus
cycles. Recorded purely as documentation — no code in this Release
models timing (see `accuracy_classification.md`).

## No extension words

All instruction information (register number, immediate value) is
packed into the single 16-bit opcode word. `pc` advances by exactly 2
after MOVEQ, identical to NOP's PC-advance behavior.

## What this Release does not implement

Any addressing mode other than the destination being a data register
(MOVEQ has no other form on real hardware — it is architecturally
register-only). Any other instruction that shares MOVEQ's register-
only, simple-flag shape (CLR, NOT, EXT, SWAP) — deliberately deferred
to a later Release, see the parent Release Document, Section 15.
