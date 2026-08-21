# Technical Specification — BTST/BCHG/BCLR/BSET Dn,(An) Semantics
Release: R0253_CPU_Bit_Manipulation_Memory_Ai

## Objective
Derive `BTST`/`BCHG`/`BCLR`/`BSET Dn,(An)`'s encoding and CCR effects
precisely enough to implement and test them without ambiguity, per
Manifest Sec 4.2 ("Historical Accuracy Over Convenience"), for the
register bit-number source, Address Register Indirect destination
form.

## Encoding

```
BTST Dn,(An): 0000 sss 1 00 010 rrr
BCHG Dn,(An): 0000 sss 1 01 010 rrr
BCLR Dn,(An): 0000 sss 1 10 010 rrr
BSET Dn,(An): 0000 sss 1 11 010 rrr
```

Identical to R0243's own register-bit-number Dn form except the mode
field (bits 5-3) is `010` (Address Register Indirect) instead of `000`
(Data Register Direct). `sss` (bits 11-9) remains the bit-number
SOURCE register (Dn); `rrr` (bits 2-0) is now the address register
(`An`) instead of the destination data register.

`AM_CPU_OPCODE_BTST_AI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_BTST_AI_MATCH = 0x0110` (R0243's own `BTST_DN_DN_MATCH
= 0x0100`, with the mode field bits `010` ORed in at bits 5-3:
`0x0100 | 0x0010 = 0x0110`).
`AM_CPU_OPCODE_BCHG_AI_MATCH = 0x0150` (`0x0140 | 0x0010`).
`AM_CPU_OPCODE_BCLR_AI_MATCH = 0x0190` (`0x0180 | 0x0010`).
`AM_CPU_OPCODE_BSET_AI_MATCH = 0x01D0` (`0x01C0 | 0x0010`).

`MASK = 0xF1F8` - the SAME mask shape R0243's own Dn form used
(wildcard bits 11-9 for the bit-number source register, wildcard bits
2-0 for the destination register), since the mode field (bits 5-3) is
still fully fixed, just at a different fixed value.

Cross-checked against a well-known real-hardware opcode value with the
bit-number source register explicitly ORed in: `BTST D1,(A0) = (0x0110
| (1 << 9)) = 0x0310`.

## GENUINELY NEW: bit number modulo 8, not modulo 32

Re-derived directly from Musashi's own `btst,8,r`/`bchg,8,r`/
`bclr,8,r`/`bset,8,r` reference handlers:

```c
uint mask = 1 << (DX & 7);   /* modulo 8, NOT DX & 0x1f (modulo 32) */
```

This is not an assumption transferred from R0243's own Dn-form formula
(`bit_number = cpu->d[reg_bitnum] % 32u`) - the destination is now a
single BYTE in memory (8 bits), not a 32-bit register, so the bit
number's own valid range is genuinely different. Proven with a
dedicated test using bit-number `9` (`9 % 8 = 1`, but `9 % 32 = 9` -
these two moduli disagree on this input, so the test positively
distinguishes "modulo 8 correctly implemented" from "modulo 32
mistakenly reused").

## GENUINELY NEW: BTST's own first fallible operation

R0243's own `BTST Dn,Dn` handler never touches Memory at all (`(void)
memory;` in its own source) - it is one of the few instructions in
this project with NO fallible operation whatsoever. `BTST Dn,(An)`
introduces Memory access for the first time in BTST's own history: the
destination byte must be READ before its tested bit can be examined,
and that read can fail. Proven with a dedicated test pointing `An` at
an address one byte past `AM_MEMORY_INTERIM_SIZE` (1024), confirming
`AM_ERROR_INVALID_ARGUMENT` and a completely unchanged cpu state.

## GENUINELY NEW: BCHG/BCLR/BSET's own genuine Memory read-modify-write

Reuses the exact same "read destination, compute the new value, write
destination, commit ONLY after both operations succeed" idiom
`handle_addq_b_ai`'s own R0230 shape established for arithmetic - here
applied to a bit-test-and-modify operation instead. The destination
byte is read first; if that read fails, the cpu is left completely
untouched (same as BTST's own new failure mode). If the read succeeds,
the bit is tested (supplying Z, from the PRE-modification value,
exactly as R0243's own Dn form established) and the modified byte is
written back; if THAT write fails, the cpu is likewise left completely
untouched (the read already succeeded, so no flags or registers have
been touched yet at that point).

## Address computed via `read_address_register` alone

No extension word - Address Register Indirect's own simplest
addressing shape, matching LEA's/PEA's own AI submode (R0241/R0242)
and ADDQ's/SUBQ's own Ai form (R0230/R0231). `pc += 2` unconditionally
(opcode word only).

## Every other fact re-confirmed unchanged from R0243's own establishment

- **Z is set from the tested bit's own PRE-modification value**
  (reusing `set_z_flag_from_tested_bit` unchanged) - re-confirmed with
  dedicated tests per mnemonic showing both directions (bit was zero /
  bit was nonzero), now sourced from the Memory byte read rather than
  a register read.
- **N/V/C are entirely unaffected** - re-confirmed with a dedicated
  poisoned-N/V/C test per mnemonic.
- BCHG/BCLR/BSET's own "every OTHER bit of the byte is untouched"
  property - re-confirmed with dedicated tests using a byte with
  multiple bits set, checking the untested bits survive the
  read-modify-write unchanged.

## Register-field roles and same-register handling

Bits 11-9 (the bit-number source register) and bits 2-0 (the address
register) are ordinary register-field reads with no interaction
between them - unlike the register-count Shift/Rotate family's own
same-register hazard (where the SAME register field serves two roles),
here the two roles are always DIFFERENT register FILES (a Dn for the
bit number, an An for the address), so there is no read-before-write
ordering hazard to prove for this Release.

## Non-collision, against the Dn form and the immediate form

Confirmed by dedicated regressions per mnemonic: a Dn-form-shaped
opcode (mode = 000) still decodes as the Dn destination form,
confirmed by pointing its own address register at a deliberately
INVALID address and observing the instruction still succeeds (proving
Memory was never touched); the Memory-shaped opcode (mode = 010)
correctly reads/writes the memory byte rather than the Dn register,
confirmed by giving D0 (the Dn-form's own would-be destination) a
DIFFERENT bit pattern than the memory byte and observing the
instruction's own effect tracks the memory byte, not D0.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0x0110`/`0x0150`/
`0x0190`/`0x01D0` before writing any code.

## What remains deferred

Every other Memory `<ea>` addressing mode for Bit Manipulation
(Post-Increment, Pre-Decrement, Displacement, Indexed, Absolute
Short/Long). The immediate-bit-number form's own Memory `<ea>`
destination.
