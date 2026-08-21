# Technical Specification — LSL/LSR Address Semantics
Release: R0276_CPU_Shift_Rotate_Lsl_Lsr_Address

## Objective
Derive the encoding and CCR effects of `LSL.W <ea>` and `LSR.W <ea>`
across all seven legal data-alterable addressing forms precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding: reusing R0275's own already-derived opcode sub-format

R0275's own Gate 0 research established the Shift/Rotate memory
form's own opcode sub-format: `1110 0 tt d 11 mmm rrr`. This Release
reuses that derivation directly, substituting `tt=01` (Logical Shift)
for `00` (Arithmetic Shift) — the same two-bit type value the
register form's own R0246 comment already established for LSL/LSR.
Base MATCH per mnemonic (mode=`000` placeholder): LSR=`0xE2C0`,
LSL=`0xE3C0`. Applying the SAME `+0x008`-per-mode offset ladder:

```
LSR.W (An): MASK 0xFFF8, MATCH 0xE2D0
LSL.W (An): MASK 0xFFF8, MATCH 0xE3D0
(remaining six forms per mnemonic follow the identical ladder)
```

No new bit-level research was required — R0275's own derivation
already established the type field's own position (bits 10-9) and
confirmed the memory-form marker (bits 7-6=`11`) and direction bit
(bit 8) apply uniformly across all eight mnemonics in this family.

## The compute step: identical between ASL/LSL, and between ASR/LSR modulo one difference each

**LSL vs. ASL**: the shift computation itself is IDENTICAL —
`result = (value << 1) & 0xFFFF`, `is_carry = bit 15 of value`. Only
the V formula differs: ASL computes V from whether the top two bits
differ; LSL's own Dn-only forms (R0246) already establish V is
ALWAYS CLEAR for LSL, with no top-bits check at all — re-confirmed
here, not assumed to carry over from ASL's own memory-form shape.

**LSR vs. ASR**: both start from `value >> 1` and both set
`is_carry` from bit 0 of the original value, but ASR sign-extends the
result (`result |= 0x8000` when the original value was negative)
while LSR does not — the result is a plain zero-filled unsigned right
shift. V is ALWAYS CLEAR for both ASR and LSR, so this piece of the
formula carries over unchanged.

## PC advancement: identical to ASL's/ASR's own R0275 shape

AI/PI/PD: `pc += 2`. DI/IX/AW: `pc += 4`. AL: `pc += 6`. Uniform per
addressing form, unchanged from R0275's own already-derived table.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all fourteen new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same fourteen values before writing any test code: zero
hits — no pre-existing regression tests required updating.

## Transformed-handler verification

These 14 handlers were derived by a mechanical, scripted
transformation of ASL's/ASR's own already-frozen R0275
`handle_asl_w_*`/`handle_asr_w_*` source, split into two halves (the
ASL portion transformed into LSL, the ASR portion transformed into
LSR) and processed independently:

- **ASL → LSL**: removed the `top_bits`/`is_overflow` declarations
  and computation entirely, and removed the conditional V-setting
  block, leaving an unconditional V clear (the identical simplified
  CCR-block shape ANDI's own R0271 memory-form transformation already
  established for a different mnemonic family's own V-always-clear
  case).
- **ASR → LSR**: removed the `is_negative` declaration and the
  sign-extension conditional, leaving a plain unsigned right shift.

The transformation script asserted the complete absence of leftover
`is_overflow`, `top_bits`, and `is_negative` tokens, and the complete
absence of `handle_asl_`/`handle_asr_` naming, across its own output
before the result was ever spliced into `am_cpu.c`. A representative
sample (AI, DI, for both mnemonics) was read in full before the table
was wired, confirming the compute-step and CCR-formula transformations
matched this derivation exactly.
