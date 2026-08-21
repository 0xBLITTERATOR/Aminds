# Technical Specification — CMPI Semantics
Release: R0265_CPU_Cmpi_Register

## Objective
Derive the encoding and CCR effects of `CMPI.B/.W/.L #imm,Dn`
precisely enough to implement and test it without ambiguity, per
Manifest Sec 4.2 ("Historical Accuracy Over Convenience").

## The question that opened this Release: is CMPI already implemented under a different name?

While scoping the next Release after R0264 (CLR/NOT memory forms), the
milestone tracking file's own "Next Atomic Action" section listed
"ADDI/SUBI/CMPI/ANDI/ORI/EORI" as entirely unscoped. This looked
suspicious: `tests/machine/test_cpu_cmp.c` clearly already contains
passing tests named `test_cmp_l_imm_dn_*`, `test_cmp_b_imm_dn_*`,
`test_cmp_w_imm_dn_*` — names that read, on the surface, like exactly
what "CMPI" would be. Rather than trust either the milestone note (
"unscoped") or the surface-level test-name resemblance ("must already
exist"), a Gate 0 research pass was run specifically to settle this by
direct encoding inspection.

**Answer: both are correct, and they are NOT the same thing.**
`AM_CPU_OPCODE_CMP_L_IMM_DN_MATCH = 0xB1FC` decodes as `1011 000 010
111100`: top nibble `0xB` (CMP's own already-frozen general opcode),
opmode `010` (long, ea-and-Dn-to-Dn), EA field `111100` = mode 111
(other), register 100 = immediate addressing mode used as CMP's own
general-opcode SOURCE. This is a real, independently legal 68000
encoding — immediate addressing is a legal source for CMP's own
general opcode, the same way it is for MOVE, ADD, SUB, AND, OR (all of
which already implement their own `_IMM_DN` forms using this same
general-opcode-with-immediate-EA shape, R0009-R0018-era). It is
genuinely NOT CMPI. CMPI is Motorola's own SEPARATE, dedicated opcode
for "compare immediate to Dn" — `0000 1100 ss mmm rrr`, top nibble
`0000` — which no prior Release in this codebase had ever touched. The
milestone note was correct; the test names were simply testing a
different, coincidentally-similar-sounding, but real and distinct
instruction.

## Why EOR has no equivalent "already implemented under a different name" possibility

The same Gate 0 pass checked whether ADDI/SUBI/ANDI/ORI/EORI might
have the same "already implemented under the general opcode" shape
CMP/ADD/SUB/AND/OR all share. ADD/SUB/AND/OR/CMP all do (each already
has its own `_IMM_DN` form via the general-opcode-immediate-EA path).
EOR does not: EOR's own general opcode is one-directional (source
always Dn, destination always the `<ea>` field) — there is no EA-field
slot an immediate could occupy on EOR's own general opcode, since EOR
never uses `<ea>` as a source. This means EORI is not merely a
"second encoding for an effect this codebase can already produce" the
way CMPI is — it would be the FIRST way to get an immediate value
XORed into a register at all. This distinction matters for scoping
EORI's own eventual Release: unlike CMPI (which reuses an
already-proven flag formula end to end), EORI would need its own fresh
verification that no other path in this codebase already produces its
effect.

## Encoding

CMPI's own opcode nibble (`0000`) has never been touched by any
mnemonic in this codebase. Bit Manipulation's own immediate-bit-number
forms (BTST/BCHG/BCLR/BSET `#imm,<ea>`, R0254-R0257) DO live inside
this same top nibble, but at top byte `0x08` (`0000 1000 oo mmm rrr`)
— a structurally adjacent but distinct region from CMPI's own `0x0C`,
confirmed non-colliding by direct bit comparison (`0000 1100` vs
`0000 1000` differ in bit 2) before writing any code.

```
CMPI.B Dn: MASK 0xFFF8, MATCH 0x0C00
CMPI.W Dn: MASK 0xFFF8, MATCH 0x0C40
CMPI.L Dn: MASK 0xFFF8, MATCH 0x0C80
```

The size field (`ss`, bits 7-6) occupies the same position and
step-value convention MOVE's own R0009 and ADD's own R0013 already
established. This Release fixes the mode field at `000` (Dn-only) —
CMPI's own memory `<ea>` destination forms are deliberately deferred.

## CCR: identical to ordinary CMP, reused verbatim

Confirmed by direct comparison against `handle_cmp_l_dn_dn`'s own
formula (R0012/R0015): N/Z/V/C set from `Dn - immediate`, X
unaffected. Since CMPI's own real-hardware flag behavior IS ordinary
CMP's flag behavior (both mnemonics document the identical CCR effect
in the Motorola manual), there was no new formula to derive — only the
opcode shape and the destination-register-field position (bits 2-0,
not bits 11-9, since CMPI's own encoding has no separate source
register field the way CMP's general opcode does) needed genuine new
work.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for the `0x0C` opcode byte
before writing any code: zero hits. `grep`'d the entire test tree for
all three new MATCH values (`0x0C00`, `0x0C40`, `0x0C80`) before
writing any test code: zero hits, meaning zero pre-existing regression
tests required updating — continuing the discipline R0264 established
of verifying this exhaustively rather than assuming it from a Gate 0
prediction alone.
