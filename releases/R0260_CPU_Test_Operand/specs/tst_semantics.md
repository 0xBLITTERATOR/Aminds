# Technical Specification — TST Semantics
Release: R0260_CPU_Test_Operand

## Objective
Derive the encoding and CCR effects of `TST.B/.W/.L Dn` precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience").

## Why this Release exists: the status assessment's own finding

This session conducted a comprehensive, read-only status assessment
of the entire CPU implementation against the full Motorola MC68000
specification immediately after R0259's own freeze. Its own single
most actionable finding for scoping THIS Release: TST and MOVEA are
both among the highest-frequency real-world 68000 opcodes, and both
were entirely unimplemented (`grep -c AM_CPU_OPCODE_TST_` and
`AM_CPU_OPCODE_MOVEA_` both returned zero against the pre-R0260
header). TST is chosen first specifically because it opens a
brand-new, self-contained opcode line (`0x4Axx`) with zero coupling
to any already-frozen family's own addressing-mode grid, mirroring
CLR's/NOT's own R0006 precedent for a genuinely new single-operand
opcode line — the safest possible "new mnemonic" shape per the
Release Optimization Protocol's own "batch aggressively when a
pattern is proven" principle, since this pattern (new Dn-only
single-operand opcode line, `MASK = 0xFFF8`) has already been proven
twice (CLR, NOT).

## Encoding: the SAME size-field arithmetic CLR/NOT already established

`0100 1010 ss mmm rrr` — top byte `0x4A` (opcode class `0100101`),
size field `ss` (bits 7-6: `00`=byte, `01`=word, `10`=long — `11` is
reserved for TAS, a structurally adjacent but entirely separate
mnemonic occupying the same top byte, out of scope here), mode field
`mmm` forced to `000` (Dn direct) for this Release's own Dn-only
scope, register field `rrr` free.

```
TST.B Dn: 0100 1010 00 000 rrr  ->  MASK 0xFFF8, MATCH 0x4A00
TST.W Dn: 0100 1010 01 000 rrr  ->  MASK 0xFFF8, MATCH 0x4A40
TST.L Dn: 0100 1010 10 000 rrr  ->  MASK 0xFFF8, MATCH 0x4A80
```

Verified by direct bit construction against CLR's/NOT's own already-
frozen size-field arithmetic (`+0x40` per size step from the byte
base) — the SAME shift CLR's own `0x4200`/`0x4240`/`0x4280` and NOT's
own `0x4600`/`0x4640`/`0x4680` already established, applied here to a
new top byte (`0x4A` instead of `0x42`/`0x46`).

## Why all three sizes were scoped together, unlike CLR's/NOT's own two-release split

CLR's own byte/word forms (R0104) followed its own `.L` form (R0006)
in a SEPARATE Release specifically because NOT's own byte/word forms
needed a genuinely new per-size derivation (a fresh bitwise complement
computed at each width, `byte_result = (uint8_t)(~(Dn & 0xFF))`, then
sign-extended for N). TST has no such derivation at all: it computes
NOTHING — only reads the destination's own low `.B`/`.W`/`.L` slice
and derives N/Z from it directly, using the SAME two-sided
partial-width idiom already established at MOVE.B/W (R0009) and
ADD.B/W (R0013): `set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)value)`
for `.B`, the equivalent `(int16_t)` cast for `.W`, and the raw
32-bit value directly for `.L`. Splitting this Release by size would
not have reduced risk the way it did for CLR's/NOT's own original
split, since there is no per-size formula divergence to isolate.

## CCR effect: N/Z from the tested value; V/C unconditionally cleared; X unaffected

Re-derived independently (not merely assumed from CLR's own shape,
since TST's own N/Z source is genuinely different — CLR's own N/Z is
always the FIXED value zero regardless of width, while TST's own N/Z
depends on the actual register contents): N is set if the tested
value's own sign bit (bit 7/15/31 depending on width) is 1; Z is set
if the tested value is exactly zero at that width; V and C are
unconditionally cleared (TST never overflows or carries, since it
performs no arithmetic); X is left completely unaffected (not cleared,
not set — simply untouched), matching every prior single-operand
mnemonic's own established X convention in this codebase.

## The genuinely distinguishing fact this Release establishes: TST never writes back

Every prior single-operand mnemonic in this codebase (CLR, NOT)
modifies its own destination. TST is the FIRST that does not — its
own destination register is left byte-for-byte identical after
execution, confirmed by a dedicated test at every size using a
poisoned register pattern that would immediately reveal any accidental
write.

## Real hardware's own legal `<ea>` for TST, and this Release's own Dn-only scope

Real MC68000 hardware's own legal `<ea>` for TST is Dn plus every
data-alterable memory mechanism ((An), (An)+, -(An), d16(An),
d8(An,Xn), abs.W, abs.L). An direct, immediate, and PC-relative are
explicitly ILLEGAL as a TST destination on the 68000 (immediate and
An direct because TST's own semantics require a genuine data location
to test, not a compile-time constant or an address register;
PC-relative because it is read-only control addressing that the
68000's own encoding table does not extend to TST at all — this
becomes legal only on the 68020 and later). This Release covers Dn
only; the seven Memory `<ea>` mechanisms remain out of scope, mirroring
CLR's/NOT's own still-open Memory-`<ea>` gap this session's own status
assessment explicitly flagged as a "reads as done but is Dn-only"
limitation.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for `0x4A00`/`0x4A40`/`0x4A80`
before writing any code. TAS's own eventual size-field-`11` MATCH
values (`0x4AC0`-`0x4AFF`) are structurally disjoint from TST's own
size-field-`00`/`01`/`10` space by construction — confirmed no overlap
is possible regardless of scope, since the size field is a 2-bit
partition with no shared value between the two mnemonics' own
intended encodings.
