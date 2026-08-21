# Technical Specification — ASL/ASR Dx,Dy Semantics (Register-Count)
Release: R0249_CPU_Shift_Rotate_Asl_Asr_Register

## Objective
Derive `ASL`/`ASR Dx,Dy`'s encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience"), for the register-count,
Dn-destination, `.L`-size-only form.

## Encoding

```
ASL.L Dx,Dy: 1110 xxx 1 10 1 00 yyy
ASR.L Dx,Dy: 1110 xxx 0 10 1 00 yyy
```

Same `1110 ccc d ss i tt rrr` table shape the quick-count family
(R0245-R0248) established, with bit 5 (`i`) now `1` (register count)
instead of `0` (quick count); bits 11-9 (`ccc`, here `xxx`) are now
the SOURCE register holding the count (`Dx`), not a data field; bits
2-0 remain the destination register (`Dy`).

`AM_CPU_OPCODE_ASL_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ASL_L_DN_R_MATCH = 0xE1A0` (the quick-form's own MATCH,
`0xE180`, with bit 5 set: `0xE180 | 0x0020 = 0xE1A0`).
`AM_CPU_OPCODE_ASR_L_DN_R_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ASR_L_DN_R_MATCH = 0xE0A0` (`0xE080 | 0x0020`).

Cross-checked against a well-known real-hardware opcode value with the
count register explicitly ORed in: `ASL.L D1,D0 = (0xE1A0 | (1 << 9))
= 0xE3A0`.

## Bit 5 is INCLUDED in the mask - quick-count and register-count opcodes structurally cannot collide

Direct inspection of `0xF1F8` in binary (`1111 0001 1111 1000`) shows
bit 5 is part of the mask's own fixed portion (bits 8, 7-4 are all
`1`), not the wildcarded `ccc`/`rrr` fields. Since the quick-count
form's own MATCH always has bit 5 = `0` and the register-count form's
own MATCH always has bit 5 = `1`, no value of the wildcarded fields
can ever make one form's opcode equal the other's - re-confirmed by
direct bit arithmetic before writing any code, not merely assumed
because the two forms "feel similar."

## GENUINELY NEW ARCHITECTURE: a three-way branch on the count

The quick-count form's own count field is always 1-8 - it can never be
0, and it can never reach 32 or beyond. The register-count form's own
count (`Dx & 0x3F`) spans the full 0-63 range, exposing two entirely
new execution paths Musashi's own `asl,32,r`/`asr,32,r` handlers
branch on explicitly:

### 1. `count == 0`

The destination is left COMPLETELY UNCHANGED. `C` is CLEARED. `X` IS
NOT TOUCHED AT ALL - re-confirmed by direct inspection of Musashi's
own handlers, neither of which assigns `FLAG_X` in this branch. This
is the ONLY case in the entire Shift/Rotate family (quick-count or
register-count, any mnemonic) where a SHIFT instruction does not set
`X = C` together - every other Shift case (ASL/ASR/LSL/LSR at any
nonzero count) always does. `N`/`Z` are still freshly computed from
the (unchanged) value; `V` is unconditionally cleared.

Proven with a dedicated test per mnemonic that poisons `X` (and `C`)
to a known SET value beforehand, confirming `X` survives unchanged
while `C` is freshly cleared - positively distinguishing "X is left
alone" from "X happens to already match the new C value" (the same
two-sided discipline ROL's own R0247 X-independence tests used).

### 2. `1 <= count < 32`

Reuses the quick-count form's own proven result/`C`/`X`/`V` formulas
unchanged - re-confirmed to transfer correctly, not merely assumed,
by the 1152-case numeric cross-check described below (which exercises
this full range as part of its own sweep).

### 3. `count >= 32`

A range the quick-count form's own 1-8 field can never reach. The
result collapses to a fixed value:

- **ASL**: result is always `0`. `C`/`X` take bit 0 of the ORIGINAL
  value ONLY when `count == 32` EXACTLY; for every count strictly
  greater than 32, `C`/`X` are unconditionally CLEAR regardless of the
  original value's own bit 0. `V` collapses to a simple "original
  value nonzero" test - no longer the multi-bit "top N bits identical"
  comparison the `1 <= count < 32` branch uses, since every original
  bit has now been shifted out.
- **ASR**: result is `0xFFFFFFFF` if the original value was negative
  (the sign bit has propagated all the way through), or `0` if
  non-negative. `C`/`X` take that SAME sign bit's own value, for EVERY
  count `>= 32` alike - genuinely different from ASL's own
  count-sensitive behavior, since ASR's `C`/`X` never depend on the
  EXACT count value once `count >= 32`, only on the original value's
  sign. `V` remains always clear, matching every other ASR branch.

Proven with a dedicated test demonstrating ASL's own `count == 32`
vs. `count > 32` divergence (same operand, different results for
`C`/`X`), and a separate dedicated test demonstrating ASR's own
sign-only behavior holds identically at `count == 32` and at a larger
count (`count = 40`) with an operand whose bit 0 differs from its sign
bit, ruling out an implementation that accidentally copies ASL's own
count-sensitive shape onto ASR.

## Independent verification performed before any handler code was written

A standalone 1152-case numeric cross-check: the closed-form formulas
above, for both ASL and ASR, compared against an independently-coded
bit-by-bit reference implementation (`ASL`: a literal one-bit-at-a-time
left-shift loop; `ASR`: a literal one-bit-at-a-time
sign-preserving right-rotate-style loop), across all 64 possible
`count` values (`0` through `63`) times 9 representative 32-bit
operand patterns (`0x00000001`, `0x80000000`, `0xFFFFFFFF`,
`0x12345678`, `0xAAAAAAAA`, `0x55555555`, `0x00000000`, `0xFFFFFFFE`,
`0x7FFFFFFF`), times both directions. Zero mismatches across all 1152
checks.

## Register-field roles are REVERSED relative to the quick-count form

Bits 11-9 select the SOURCE register holding the count (`DX` in
Musashi's own naming), while bits 2-0 remain the destination register
being shifted (`DY`) - both are ordinary register-field reads, no new
addressing-mode mechanism. When the SAME register is used for both
roles (e.g. `ASL.L D3,D3`), the count must be read from the register's
OWN value BEFORE that register is overwritten with the shift result -
the same "read all inputs before writing any output" discipline
already established by other same-register cases in this project.
Proven with a dedicated test per mnemonic (`ASL.L D3,D3` with
`D3 = 2`, expecting `count = 2, a = 2, result = 8`; `ASR.L D3,D3` with
`D3 = 0x80000002`, expecting `count = 2, a = 0x80000002, result =
0xE0000000`).

## No fallible operation

Both forms operate purely on registers - no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, against the quick-count form and against the sibling mnemonic

Confirmed by dedicated regressions: a quick-count-shaped opcode
(bit 5 = 0) still decodes as a quick shift, not misread as a
register-count opcode reading the count-source register's own value;
ASL's own and ASR's own real register-count opcodes (differing only in
`d`, bit 8) each decode through their own handler.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0xE1A0`/`0xE0A0` and every
already-ORed-in real opcode value used in this Release's own tests
before writing any code.

## What remains deferred

The remaining six register-count Shift/Rotate mnemonics (LSL/LSR,
ROL/ROR, ROXL/ROXR). `.B`/`.W` sizes for the register-count form.
Every Memory `<ea>` destination form.
