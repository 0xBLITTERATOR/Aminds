# Technical Specification — ROL/ROR Address Semantics
Release: R0277_CPU_Shift_Rotate_Rol_Ror_Address

## Objective
Derive the encoding and CCR effects of `ROL.W <ea>` and `ROR.W <ea>`
across all seven legal data-alterable addressing forms precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience").

## Encoding: reusing R0275's own already-derived opcode sub-format

R0275's own Gate 0 research established the Shift/Rotate memory
form's own opcode sub-format: `1110 0 tt d 11 mmm rrr`. This Release
reuses that derivation directly, substituting `tt=11` (Rotate) — the
same two-bit type value the register form's own R0247 comment already
established for ROL/ROR. Base MATCH per mnemonic (mode=`000`
placeholder): ROR=`0xE6C0`, ROL=`0xE7C0`. Applying the SAME
`+0x008`-per-mode offset ladder:

```
ROR.W (An): MASK 0xFFF8, MATCH 0xE6D0
ROL.W (An): MASK 0xFFF8, MATCH 0xE7D0
(remaining six forms per mnemonic follow the identical ladder)
```

No new bit-level research was required.

## The compute step: a genuine rotate, not a shift

Unlike ASL/ASR/LSL/LSR (each a shift, where the bit shifted out is
lost), ROL/ROR wrap the shifted-out bit back around to the opposite
end: `result_ROL = ((value << 1) | (value >> 15)) & 0xFFFF`,
`result_ROR = ((value >> 1) | (value << 15)) & 0xFFFF`. This is
structurally distinct enough from both shift families that this
Release wrote fresh per-form templates for the compute step, rather
than transforming ASL's/ASR's or LSL's/LSR's own frozen source —
the shift computations in those Releases have no rotate-wrap term to
reuse.

## CCR: X deliberately left entirely untouched — the family's own genuinely-new-relative-to-Shift finding, re-confirmed here

ROL's/ROR's own Dn-only forms (R0247) already established the single
most consequential CCR difference in the entire Shift/Rotate family:
rotate instructions NEVER touch X at all, in contrast to every Shift
instruction (ASL/ASR/LSL/LSR), which each set `X = C` together. This
Release re-confirms that finding for the memory form rather than
assuming it carries over automatically: the CCR-update block clears
only V and C (`cpu->sr & ~(V | C)`), deliberately omitting X from the
clear mask entirely — X's own bit is left byte-for-byte as it was
before the instruction executed, regardless of whether C is freshly
set or cleared. `V` is ALWAYS CLEAR (unchanged from every Shift/
Rotate memory-form Release so far). `C` = the bit rotated out
(original bit 15 for ROL, original bit 0 for ROR) — the same bit
position each mnemonic's own shift-family counterpart (ASL/ASR)
already uses, just rotated back in rather than discarded.

## Why fresh templates rather than a transformation from ASL/ASR or LSL/LSR

Both prior memory-form Shift/Rotate transformations (R0276 from
R0275) preserved the SAME CCR-clear mask shape
(`V | C | X`) across the transformation, only changing which flags
get conditionally re-set afterward. ROL/ROR's own mask is
structurally different — it omits X from the clear mask entirely,
not just from the conditional re-set. A text-substitution
transformation risks either leaving a stray `AM_CPU_SR_X` in the
clear mask (silently reintroducing the Shift-family X-mirrors-C
behavior) or requiring a bespoke substitution rule solely for this
one difference. Writing fresh templates, explicitly reusing R0247's
own `cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C)` mask verbatim,
removes this risk entirely by construction rather than by a
transformation script's own correctness.

## PC advancement: identical to every prior Shift/Rotate memory-form Release

AI/PI/PD: `pc += 2`. DI/IX/AW: `pc += 4`. AL: `pc += 6`.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all fourteen new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same fourteen values before writing any test code: zero
hits — no pre-existing regression tests required updating.

## Handler verification

A representative sample (AI, AL, for both mnemonics) was read in full
before the table was wired, confirming the rotate-wrap compute step
and the X-omitted-from-clear-mask CCR formula matched this derivation
exactly, and that no stray `AM_CPU_SR_X` token appeared anywhere in
the generated source.
