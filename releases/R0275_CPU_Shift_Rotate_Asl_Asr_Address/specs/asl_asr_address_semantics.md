# Technical Specification — ASL/ASR Address Semantics
Release: R0275_CPU_Shift_Rotate_Asl_Asr_Address

## Objective
Derive the encoding and CCR effects of `ASL.W <ea>` and `ASR.W <ea>`
across all seven legal data-alterable addressing forms precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience").

## A genuinely different opcode sub-format, not an offset-ladder extension

Every prior memory-form Release in this codebase (CLR/NOT R0264,
CMPI R0267, ADDI/SUBI/ANDI/ORI/EORI R0269-R0273, TST R0274) derived
its own memory-form MATCH values by applying MOVEA's own R0261
`+0x008`-per-mode offset ladder to an ALREADY-IMPLEMENTED Dn-only
opcode base. The Shift/Rotate memory form cannot be derived this way:
it is a structurally distinct opcode sub-table within the same
`1110`-prefixed top nibble, distinguished from the register forms by
repurposing the register form's own 2-bit size field (`ss`, normally
`00`/`01`/`10` for B/W/L) to the otherwise-illegal value `11`.

```
Register form (R0245-R0258): 1110 ccc d ss i tt rrr
Memory form   (this Release): 1110 0  tt d 11 mmm rrr
```

- **bit 11 = `0`** (fixed) — the register form's own count/register
  field slot, forced to 0 since the memory form has no count field at
  all (the shift/rotate amount is always exactly 1).
- **bits 10-9 = `tt`** — type: `00`=AS, `01`=LS, `10`=ROX, `11`=RO.
  SAME 2-bit values as the register form's own `tt` field (R0245's
  own comment already documents this exact 4-value scheme), but at a
  DIFFERENT bit position (10-9 here vs. 4-3 in the register form).
- **bit 8 = `d`** — direction, `1`=left, `0`=right. SAME bit position
  as the register form's own `d` field.
- **bits 7-6 = `11`** — fixed, the memory-form marker itself. This
  occupies the register form's own size-field position, a value the
  register form can never produce (its own size field is always
  `00`/`01`/`10`), so no ambiguity is possible between the two
  opcode sub-formats.
- **bits 5-0 = `mmm rrr`** — the `<ea>` (mode+register), restricted
  to the seven memory-alterable forms: `(An)`, `(An)+`, `-(An)`,
  `(d16,An)`, `(d8,An,Xn)`, `(xxx).W`, `(xxx).L`. Dn is excluded (it
  already has its own separate encoding, R0245-R0259); An-direct is
  excluded (address registers are never valid shift/rotate targets);
  PC-relative and immediate modes are excluded (non-alterable). The
  identical exclusion set CLR's/NOT's own R0264 and every subsequent
  memory-form Release has established.

## Derivation, confirmed via dedicated Gate 0 research

Because this is a genuinely different opcode sub-format rather than
an offset-ladder extension, a dedicated Gate 0 research pass was
performed BEFORE any code was written, deriving the exact bit
positions above and cross-checking the resulting MATCH values against
Musashi's own opcode-info table (approved secondary cross-check only,
per Manifest Sec 4.3.1's own source-authority ordering — Motorola
manual conventions remain primary). Base MATCH values (mode=`000`
placeholder, not itself reachable — the same convention
`CLR_B_MATCH`/`NOT_B_MATCH` already established): ASR=`0xE0C0`,
ASL=`0xE1C0`. Applying the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established:

```
ASR.W (An): MASK 0xFFF8, MATCH 0xE0D0
ASL.W (An): MASK 0xFFF8, MATCH 0xE1D0
(remaining six forms per mnemonic: PI +0x08, PD +0x10, DI +0x18,
IX +0x20, AW +0x28 (MASK 0xFFFF), AL +0x29 (MASK 0xFFFF))
```

## No adjacency hazard

Gate 0 research confirmed the entire `1110`-prefixed top nibble
(`0xE000`-`0xEFFF`) is dedicated exclusively to Shift/Rotate on the
plain MC68000 (this project's own reference hardware target — 68020+
Bit Field instructions, which also live near this range on later
processors, are explicitly out of scope). Opcodes matching
`1110 1?? d 11 mmmrrr` (bit 11=`1` combined with the memory-form
marker) are unassigned/reserved — not a naming collision with
anything else, simply not decoded by any row in this table, and would
raise Illegal Instruction (vector 4) on real hardware if ever reached.
Flagged here for the eventual exception-architecture Release's own
Gate 0, so it is not silently missed.

## The read-modify-write question: the family's first fallible Memory operation

Every prior Shift/Rotate Release (R0245-R0259) explicitly documents
"No fallible Memory operation" — both the quick-count and
register-count Dn forms operate purely on registers. This Release
combines three already-independently-proven mechanisms for the FIRST
time within this specific family:

1. **CMPI's own R0267 extension-word ordering** (for the DI/IX/AW/AL
   forms' own ea extension word).
2. **The memory-destination read-modify-write idiom** (R0059-era,
   e.g. `handle_add_l_dn_ai`): read the destination, compute, write
   the result back to the SAME address, with each fallible step
   (read, then write) returning early and leaving the CPU AND memory
   completely untouched on its own failure.
3. **ASL's/ASR's own Dn-only compute step and CCR formula** (R0245),
   narrowed to the fixed `data=1`, 16-bit-width special case.

## CCR: the `data=1`, 16-bit-width special case of the Dn-only formulas

**ASL**: N/Z from the result; `X = C` = original bit 15 (the bit
shifted out of the top); `V` set iff original bit 15 != original bit
14 (the top 2 bits differ — the `data+1=2`-bit special case of the
general "top `(data+1)` bits not all identical" rule R0245's own
comment already establishes). **ASR**: N/Z from the result; `X = C` =
original bit 0 (the bit shifted out of the bottom); `V` is ALWAYS
CLEAR (arithmetic right shift can never overflow, unchanged from the
Dn-only forms' own already-established finding); the result is
computed as an explicit sign-extending right shift (`(value >> 1) |
(0x8000 if the original value was negative)`), not a raw C signed
right-shift operator, matching this project's own established
carefulness elsewhere.

## PC advancement: uniform per addressing form

Because the memory form has no count field or immediate operand
whose width could vary, PC advancement is uniform per addressing form
for BOTH mnemonics alike — the same uniform-per-form shape TST's own
R0274 memory forms established. AI/PI/PD: `pc += 2` (opcode word
only, no ea extension word). DI/IX/AW: `pc += 4` (opcode + one
16-bit ea extension word). AL: `pc += 6` (opcode + 32-bit absolute
address).

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all fourteen new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same fourteen values before writing any test code: zero
hits — no pre-existing regression tests required updating.

## Handler-generation approach: fresh templates, no sibling to transform from

Unlike SUBI/ANDI/ORI/EORI's own memory forms (R0270-R0273), each
derived by mechanically transforming an immediately preceding
sibling's own frozen source, ASL/ASR's own memory forms have no such
sibling — this is the family's own first memory-form Release. The 14
handlers were generated from explicit per-form Python templates
(parameterized by addressing form and mnemonic), each spelling out
the full addressing computation, compute step, and CCR formula rather
than relying on any transformation script's own implicit assumptions.
A representative sample (AI, DI, AL, for both mnemonics) was read in
full before the table was wired, confirming correct pc offsets,
addressing computation, and CCR formulas matching this derivation
exactly.
