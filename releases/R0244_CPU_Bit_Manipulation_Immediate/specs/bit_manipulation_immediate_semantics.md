# Technical Specification — BTST/BCHG/BCLR/BSET #<data>,Dn Semantics
Release: R0244_CPU_Bit_Manipulation_Immediate

## Objective
Derive `BTST`/`BCHG`/`BCLR`/`BSET #<data>,Dn`'s encoding and CCR
effects precisely enough to implement and test all four mnemonics
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

```
BTST #<data>,Dn: 0000 1000 00 000 rrr, + 16-bit extension word
BCHG #<data>,Dn: 0000 1000 01 000 rrr, + 16-bit extension word
BCLR #<data>,Dn: 0000 1000 10 000 rrr, + 16-bit extension word
BSET #<data>,Dn: 0000 1000 11 000 rrr, + 16-bit extension word
```

The fixed `0000 1000` (bits 15-8, note bit 8 = `0` here, distinguishing
this form from R0243's own register form where bit 8 = `1`) replaces
R0243's own wildcarded `sss` bit-number-register field entirely —
there is no register field for the bit number in this form at all,
since it comes from the extension word instead. `mmm rrr` = `000 rrr`
(Data Register Direct, the ONLY destination mode this Release
implements, `rrr` wildcarded).

`AM_CPU_OPCODE_BTST_IMM_DN_MASK = 0xFFF8`,
`AM_CPU_OPCODE_BTST_IMM_DN_MATCH = 0x0800`.
`AM_CPU_OPCODE_BCHG_IMM_DN_MATCH = 0x0840`.
`AM_CPU_OPCODE_BCLR_IMM_DN_MATCH = 0x0880`.
`AM_CPU_OPCODE_BSET_IMM_DN_MATCH = 0x08C0`.

Cross-checked against the well-known real-hardware opcode value
`BTST #0,D0 = 0x0800` — matches this derivation exactly.

## MASK = 0xFFF8 — a NEW mask shape for this family

R0243's own register form used `0xF1F8`, wildcarding TWO 3-bit fields
(the bit-number source register at bits 11-9, the destination register
at bits 2-0). This form wildcards only ONE 3-bit field (the
destination register at bits 2-0) — bits 11-9 are now part of the
FIXED `1000` pattern, since there is no register there at all.

## `pc += 4` — a NEW value for this family

R0243's own register form used `pc += 2` (no extension word). This
form reads a 16-bit extension word holding the bit number in its low
byte (the high byte is unused/reserved on real hardware and ignored
here, matching the project's own convention of not modeling undefined
behavior beyond what's needed).

## A genuinely new failure mode: the extension-word read can fail

R0243's own register form has NO fallible Memory operation at all
(guaranteed success — the bit number and the destination are both
plain registers). This form's own extension-word read is the first
fallible operation Bit Manipulation has ever had. A dedicated test per
mnemonic places the opcode at the very end of Memory's own 1024-byte
range (so the extension-word read overruns) and confirms `cpu` is left
completely unchanged.

## Everything else: re-confirmed unchanged from R0243's own establishment

- **Z flag**: reuses `set_z_flag_from_tested_bit` without modification
  — set from the tested bit's own PRE-modification value, N/V/C
  unaffected.
- **Modulo-32 wrap**: re-confirmed (not assumed) via a dedicated test
  using bit-number 33 (`33 % 32 = 1`), the same proof R0243's own
  register form required.
- **Per-mnemonic modification rule**: identical to R0243's own
  (`BTST` reads only; `BCHG` XORs; `BCLR` ANDs with the complement;
  `BSET` ORs).

## Non-collision with the register form

Confirmed by a dedicated regression per mnemonic: the register-form
shape (R0243's own real opcode, e.g. `BTST D1,D0 = 0x0300`) still
decodes through its own handler, not misrouted through this Release's
new immediate-form handlers — proven by checking `pc` advances by 2
(the register form's own value), not 4.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for this Release's own four new
opcode values before writing any code. Found zero existing constants
or handlers in this range.

## What remains deferred

Every Memory `<ea>` destination form (bit number modulo 8, for EITHER
bit-number form); every other `0000`-prefixed instruction (ORI, ANDI,
SUBI, ADDI, EORI, CMPI, MOVEP, and the CCR/SR immediate-logic forms).
