# Technical Specification — BTST/BCHG/BCLR/BSET Dn,Dn Semantics
Release: R0243_CPU_Bit_Manipulation_Register

## Objective
Derive `BTST`/`BCHG`/`BCLR`/`BSET Dn,Dn`'s encoding and CCR effects
precisely enough to implement and test all four mnemonics without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

```
BTST Dn,Dn: 0000 sss 1 00 000 rrr
BCHG Dn,Dn: 0000 sss 1 01 000 rrr
BCLR Dn,Dn: 0000 sss 1 10 000 rrr
BSET Dn,Dn: 0000 sss 1 11 000 rrr
```

`sss` (bits 11-9) is the bit-number SOURCE register (wildcarded). The
fixed bit 8 = `1` distinguishes this register-bit-number form from the
immediate-bit-number form (out of this Release's own scope, bit 8 =
`0` there). Bits 7-6 select the mnemonic. `mmm` (bits 5-3) = `000`
fixed — Data Register Direct, the ONLY destination mode this Release
implements. `rrr` (bits 2-0) is the destination register (wildcarded).

`AM_CPU_OPCODE_BTST_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_BTST_DN_DN_MATCH = 0x0100`.
`AM_CPU_OPCODE_BCHG_DN_DN_MATCH = 0x0140`.
`AM_CPU_OPCODE_BCLR_DN_DN_MATCH = 0x0180`.
`AM_CPU_OPCODE_BSET_DN_DN_MATCH = 0x01C0`.

Cross-checked against the well-known real-hardware opcode value
`BTST D1,D0 = 0x0300` (bit-number register = D1, destination = D0):
`0x0100 + (1 << 9) = 0x0300` — matches exactly, confirming the bit-
position understanding before any code was written.

## MASK = 0xF1F8 — the same shape used throughout, for a different structural reason

Every prior mechanism using `0xF1F8` wildcarded a 3-bit quick-data or
displacement-adjacent field at bits 11-9 alongside a 3-bit register
field at bits 2-0. Here, BOTH wildcarded fields are register numbers
(the bit-number source, the destination) — a coincidental but
re-confirmed match, not assumed merely because the hex value looks
familiar.

## Z: the FIRST mnemonic family where Z is NOT "the result equals zero"

Per the Programmer's Reference Manual: "Z: Set if the bit tested is
zero. Cleared otherwise. N, V, C: Not affected." Every prior mnemonic
in this project's own history computed Z from `result == 0` (the
value AFTER any modification). Here, Z reflects the tested bit's own
value BEFORE modification (relevant for BCHG/BCLR/BSET, which do
modify the destination) — `set_nz_flags` cannot be reused, since it
would (a) compute Z from the wrong value and (b) incorrectly touch N,
which this family never affects.

A new `set_z_flag_from_tested_bit(am_cpu_t *cpu, int bit_is_zero)`
helper is introduced, placed immediately after `set_nz_flags` in
`am_cpu.c`, following this project's own helper-placement convention
(file-local, exercised immediately by the first handler that needs
it).

## Bit number: modulo 32 for a Dn destination

Confirmed via the Programmer's Reference Manual's own "modulo the
operand length" rule: a Data Register destination is always 32 bits
wide, so the bit number is taken modulo 32 — re-derived explicitly,
not assumed to be modulo 8 (which applies only to Memory `<ea>`
destinations, permanently out of this Release's own scope). A
dedicated test per mnemonic uses bit-number 33 (`33 % 32 = 1`) to
prove the wrap is applied.

## Per-mnemonic modification rule

- **BTST**: reads the bit, modifies nothing.
- **BCHG**: `cpu->d[reg_dst] ^= bit_mask`.
- **BCLR**: `cpu->d[reg_dst] &= ~bit_mask`.
- **BSET**: `cpu->d[reg_dst] |= bit_mask`.

Each computes `bit_is_zero` from the PRE-modification value of
`cpu->d[reg_dst]` before applying its own modification, ensuring Z
always reflects the ORIGINAL bit even though BCHG/BCLR/BSET also
modify the destination register in the same handler body.

## Same-register source and destination: a genuinely meaningful case

`BTST/BCHG/BCLR/BSET D0,D0` is legal and meaningful: D0's own current
value supplies BOTH the bit-number source AND the tested/modified
destination. A dedicated test per mnemonic confirms this computes
correctly (e.g., `BSET D0,D0` with `D0 = 5`: bit number = 5, bit 5 of
5 = 0, so bit 5 is set, giving `D0 = 0x25`).

## No fallible operation: guaranteed success, matching LEA's own AI submode

Like LEA's own Address Register Indirect submode (R0241), this
Release's own register-to-register form has no Memory access at all
and therefore no fallible operation — every test's own
`am_cpu_execute_instruction` call is expected to return `AM_OK`
unconditionally, re-confirmed rather than assumed.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for this Release's own four new
opcode values before writing any code. Found zero existing constants
or handlers in this range.

## What remains deferred

The immediate bit-number form (`BTST/BCHG/BCLR/BSET #<data>,<ea>`);
every Memory `<ea>` destination form (bit number modulo 8); every
other `0000`-prefixed instruction (ORI, ANDI, SUBI, ADDI, EORI, CMPI,
MOVEP, and the CCR/SR immediate-logic forms).
