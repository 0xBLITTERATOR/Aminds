# Technical Specification — TST Address Semantics
Release: R0274_CPU_Tst_Address

## Objective
Derive the encoding and CCR effects of `TST.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding: the same offset ladder, applied to TST's own Dn-form base

TST's own Dn-only forms (R0260, `0x4A00`/`0x4A40`/`0x4A80`) already
fix mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established gives every memory form directly:
AI=`+0x10`, PI=`+0x18`, PD=`+0x20`, DI=`+0x28`, IX=`+0x30`, then
mode=`111`: AW=`+0x38`, AL=`+0x39`. `MASK=0xFFFF` for AW/AL.

```
TST.B (An): MASK 0xFFF8, MATCH 0x4A10   (remaining six forms per size
use the offset ladder above)
```

## Legal addressing modes on the original MC68000

Confirmed via direct fetch (Motorola/NXP-derived instruction-set
references): TST's own legal `<ea>` on the original MC68000 is Data
Register Direct plus the seven data-alterable Memory `<ea>` forms.
Address Register Direct, Immediate, and PC-relative modes are
explicitly illegal — An-direct and PC-relative addressing for TST
were only added by the 68020 (this project targets the MC68000
specifically, per the Manifest's own reference-hardware scope), and
Immediate is illegal because TST's own semantics require a genuine
data location to test, not a compile-time constant. This is the
identical exclusion set CLR's/NOT's own R0264 and every subsequent
memory-form Release has established for the equivalent modes.

## Collision check against TAS's own future opcode space

TAS's own real MC68000 encoding is `0100101011mmmrrr` — TST's own top
byte (`0x4A`) and opmode, with the size field (bits 7-6) fixed to the
otherwise-illegal value `11` (TST's own three legal sizes occupy
`00`/`01`/`10`). Since every one of this Release's own 21 MASK values
(`0xFFF8` or `0xFFFF`) fully covers bits 7-6 within its own fixed
MATCH, none of TST's own rows can ever match an opcode with size
field `11` — TAS's own future opcode space (`0x4AC0`-`0x4AFF`) is
untouched by this Release regardless of whether TAS is ever
implemented. Confirmed by direct bit-level inspection, not merely by
grep (TAS itself is not yet implemented, so no textual collision
would show up in a grep-based check even if the mask/match logic were
wrong).

## The read-only question: simpler than CMPI's own R0267 shape

Like CMPI's own memory forms (R0267) and unlike every immediate-group
memory-form Release (ADDI/SUBI/ANDI/ORI/EORI, R0269-R0273), TST's own
memory forms are READ-ONLY — they never write back. Unlike CMPI's own
memory forms, TST has NO second operand at all: there is no immediate
to fetch, only the destination itself to read and test. This makes
TST's own memory-form handlers structurally the SIMPLEST addressing-
mode Release in the codebase's own history to date: a single fallible
memory read (destination only), followed by flag computation, with no
write-back step and no immediate-fetch step to interact with the
extension-word ordering CMPI's own R0267 first proved.

## PC advancement: uniform per addressing form, unlike every immediate-group Release

Because TST has no immediate operand whose width varies by size, its
own PC advancement is UNIFORM ACROSS SIZE for each addressing form -
a genuine structural difference from CMPI's own table (where `.L`'s
own 4-byte immediate shifted every increment upward relative to
`.B`/`.W`). AI/PI/PD: `pc += 2` (opcode word only, identical to the
Dn-only forms' own increment - no ea extension word at all for these
three forms). DI/IX/AW: `pc += 4` (opcode word + one 16-bit ea
extension word, same for all three sizes). AL: `pc += 6` (opcode word
+ one 32-bit absolute address, same for all three sizes).

## CCR: identical to TST's own Dn-only forms

N/Z from the value read, V/C UNCONDITIONALLY CLEARED, X UNTOUCHED -
reused verbatim from `handle_tst_{b,w,l}`'s own formula, the identical
simplified shape ANDI's/ORI's/EORI's own memory forms (R0271-R0273)
already re-proved for a non-arithmetic operation. Only the destination
changed from a register to a memory location.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same twenty-one values before writing any test code:
zero hits — no pre-existing regression tests required updating.

## Re-confirming the pre-existing R0260 regression test's own continued correctness

`test_tst_b_does_not_misdecode_w_l_shapes_or_memory_destination_form`
(R0260) constructs `TST.B (A0)` using offset `+0x08` from the Dn base
(`0x4A00 | 0x0008 = 0x4A08`) and asserts rejection as
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Bit-level decode: `0x0008` sets
bits 5-3 to `001` — Address Register Direct, mode `001` — a distinct,
still-illegal encoding from this Release's own AI form (mode `010`,
offset `+0x10`, `0x4A10`). The pre-existing test remains correct
unmodified: An-direct addressing is still illegal for TST (see above)
and this Release's own new mode-`010` row does not touch mode `001`
at all.

## Handler-generation approach: templates, not transformation

Unlike SUBI/ANDI/ORI/EORI's own memory forms (R0270-R0273), which
were each derived by mechanically transforming an immediately
preceding sibling Release's own source, TST's own 21 handlers were
generated from fresh per-form Python templates rather than
transforming CMPI's own R0267 source. This was a deliberate choice:
TST's own shape differs from CMPI's own in three simultaneous
dimensions (no immediate fetch, no write-back, uniform-per-size PC
advancement instead of size-dependent), and a blind text-substitution
transformation risked compounding errors across all three differences
at once - past releases' own transformations (R0270-R0273) each
differed from their own source in exactly ONE dimension (the
operator, or in ANDI's case, deleting a self-contained CCR block).
Generating from explicit per-form templates, each parameterized only
by size (byte/word/long) and left otherwise fully spelled out, kept
each of the three structural differences visible and independently
verifiable rather than folded into a substitution script's own
implicit assumptions. A representative sample (DI, IX, AL - chosen to
cover the ea-extension-word, indexed, and absolute-address cases
respectively) was read directly before wiring, confirming correct pc
offsets and addressing computation in each.
