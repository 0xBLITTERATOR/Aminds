# Technical Specification — ROXL/ROXR Address Semantics
Release: R0278_CPU_Shift_Rotate_Roxl_Roxr_Address

## Objective
Derive the encoding and CCR effects of `ROXL.W <ea>` and `ROXR.W <ea>`
across all seven legal data-alterable addressing forms precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience"). This is the closing
Release of the eight-mnemonic Shift/Rotate memory-form effort
(ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR) first opened at R0275.

## Encoding: reusing R0275's own already-derived opcode sub-format

R0275's own Gate 0 research established the Shift/Rotate memory
form's own opcode sub-format: `1110 0 tt d 11 mmm rrr`. This Release
reuses that derivation directly, substituting `tt=10` (Rotate through
Extend) — the same two-bit type value the register form's own R0248
comment already established for ROXL/ROXR. Base MATCH per mnemonic
(mode=`000` placeholder): ROXR=`0xE4C0`, ROXL=`0xE5C0`. Applying the
SAME `+0x008`-per-mode offset ladder:

```
ROXR.W (An): MASK 0xFFF8, MATCH 0xE4D0
ROXL.W (An): MASK 0xFFF8, MATCH 0xE5D0
(remaining six forms per mnemonic follow the identical ladder)
```

No new bit-level research was required.

## The compute step: a third genuinely distinct CCR relationship within this family

Derived directly from ROXL's/ROXR's own already-frozen Dn-only
handlers (R0248), narrowed to the fixed `data=1`, 16-bit-width
special case:

**ROXL**: `old_X` is read from the CPU's own CCR BEFORE the compute
step (`old_x = (cpu->sr & AM_CPU_SR_X) != 0 ? 1 : 0`);
`result = ((value << 1) | old_x) & 0xFFFF` — the OLD X value becomes
the new bit 0, filling the vacated slot the shift leaves behind (a
genuine INPUT role for X, distinct from every prior Shift/Rotate
memory-form Release, none of which ever read X as an input to their
own compute step). `is_carry` = original bit 15 (the bit rotated out
of the top).

**ROXR**: `old_X` is likewise read first;
`result = ((value >> 1) | (old_x << 15)) & 0xFFFF` — the OLD X value
becomes the new bit 15. `is_carry` = original bit 0 (the bit rotated
out of the bottom).

**CCR update, both mnemonics**: N/Z from the result; `V` is ALWAYS
CLEAR; `X = C` = the FRESHLY COMPUTED `is_carry` value (an OUTPUT
role for X, using the SAME `X = C` relationship the Shift family
(ASL/ASR/LSL/LSR) already established) — but here X plays BOTH roles
in the same instruction: it is read as an input at the start of the
compute step, then overwritten as an output at the end, using its own
pre-instruction value for the first role and a value computed from
the destination's own bits for the second. This dual role is exactly
what distinguishes ROXL/ROXR's own CCR shape from both ROL's/ROR's
own (X entirely ignored, R0277) and ASL's/ASR's/LSL's/LSR's own (X
only ever an output, never consumed, R0275/R0276).

## Why fresh templates, following R0277's own precedent rather than R0276's own transformation approach

R0276 successfully transformed ASL's/ASR's own frozen source into
LSL/LSR because both families' own CCR-clear masks share the same
shape. R0277 declined to transform ASL's/ASR's or LSL's/LSR's own
source into ROL/ROR because ROL's/ROR's own mask genuinely differs in
kind (X omitted from the clear mask entirely). ROXL/ROXR's own
situation is a THIRD distinct case again: not merely a different
clear-mask shape, but a genuinely different DATA-FLOW shape — X is
read as an input BEFORE the compute step even begins, a step no
transformation of any prior Shift/Rotate memory-form Release's own
source could produce, since none of those sources ever read X as an
input at all. Fresh per-form templates, written directly from ROXL's/
ROXR's own already-frozen Dn-only formula, were the only approach
that could correctly express this dual role without risking a
transformation script silently dropping or misplacing the old-X-read
step.

## PC advancement: identical to every prior Shift/Rotate memory-form Release

AI/PI/PD: `pc += 2`. DI/IX/AW: `pc += 4`. AL: `pc += 6`.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all fourteen new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same fourteen values before writing any test code: zero
hits — no pre-existing regression tests required updating.

## Handler verification, and closing the eight-mnemonic family

A representative sample (AI, AL, for both mnemonics) was read in full
before the table was wired, confirming the old-X-consumed-as-input
step correctly precedes the compute step, and that the CCR update
block correctly overwrites X afterward with the freshly computed
carry value. With this Release frozen, ASL, ASR, LSL, LSR, ROL, ROR,
ROXL, and ROXR all now have complete addressing-mode parity between
their own Dn-only and seven-form memory-destination shapes — the
eight-mnemonic family initiated at R0275 is closed.
