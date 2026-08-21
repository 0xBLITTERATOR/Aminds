# Technical Specification — CMPI Address Semantics
Release: R0267_CPU_Cmpi_Address

## Objective
Derive the encoding and CCR effects of `CMPI.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding: the same offset ladder, applied to CMPI's own Dn-form base

CMPI's own Dn-only forms (R0265, `0x0C00`/`0x0C40`/`0x0C80`) already
fix mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established gives every memory form directly:
AI=`+0x10`, PI=`+0x18`, PD=`+0x20`, DI=`+0x28`, IX=`+0x30`, then
mode=`111`: AW=`+0x38`, AL=`+0x39`. `MASK=0xFFFF` for AW/AL, matching
CLR's/NOT's own R0264 precedent (no separate register field survives
once mode=111 and the sub-mode is fixed).

```
CMPI.B (An): MASK 0xFFF8, MATCH 0x0C10   (remaining six forms per size
use the offset ladder above)
```

## CCR: unchanged from CMPI's own Dn-only forms, reused verbatim

N/Z/V/C from `<ea> - immediate`, X unaffected — the identical formula
R0265 already established, itself CMP's own formula (R0015). No new
derivation needed; only the source of the comparand changed from a
register to a memory read.

## The genuinely new question: extension-word ordering

Every handler in this codebase's own history before this Release
needed EITHER an immediate operand OR an addressing-mode extension
word, never both:

- CMPI's own Dn-only forms (R0265) need an immediate (the comparand)
  but no ea extension word, since Dn requires none.
- Every existing memory-form handler (ADDA, CMPA, CLR, NOT, and
  CMPI's own sibling immediate-group mnemonics R0266's own Dn-only
  forms) needs an ea extension word (or, for the Dn-only immediate
  forms, an immediate) but never both together.

CMPI's own memory forms are the first instruction shape in this
codebase requiring BOTH: an immediate comparand AND (for five of the
seven forms) an addressing-mode extension word. The ORDER in which
these two extension-word groups appear in the instruction stream is
fixed by the Motorola opcode format itself: the IMMEDIATE OPERAND
always occupies the extension word(s) immediately following the
opcode word — one 16-bit word for `.B`/`.W` (byte form uses only the
low byte, matching CMP's/CMPI's own established convention), two
16-bit words for `.L` — and any ADDRESSING-MODE extension word
(displacement, brief extension word, or absolute address) follows
AFTER the immediate, at `pc + 2 + immediate_width`.

This was derived explicitly from the instruction format (the operand
list for `CMPI #imm,<ea>` places the immediate textually before the
`<ea>`, and 68000 extension words are always laid out in the same
left-to-right order as the operands they belong to), not guessed or
assumed by analogy to a simpler case. Getting this backwards would
silently misinterpret every multi-extension-word CMPI memory-form
opcode — reading the wrong bytes as the immediate and the wrong bytes
as the displacement, producing a plausible-looking but wrong result
rather than an obvious crash, which is exactly the kind of error that
could go undetected without a targeted test.

## Proving the ordering, not just asserting it

`test_cmpi_l_di_extension_word_ordering` constructs an operand layout
where the CORRECT ordering (immediate first, displacement second) and
a WRONG swapped ordering would each compute a DIFFERENT effective
address, using DIFFERENT immediate values, landing on genuinely
different outcomes: with `A0 = 0x300`, immediate `= 5` placed at
`pc+2` and displacement `= 0x10` placed at `pc+6`, the correct
ordering compares memory at `A0+0x10 = 0x310` (deliberately set to the
value `5`) against immediate `5`, giving `Z=1`. A wrong ordering that
read the displacement first and the immediate second would instead
compare memory at `A0+5 = 0x305` (left at its own zero default from
`am_memory_init`) against a wrong immediate of `0x10`, giving `Z=0`
instead. The two outcomes are observably different — Z set vs. clear —
so this test would have failed loudly had the ordering been
implemented backwards, rather than passing by coincidence.

## PC advancement

Per form (opcode word + immediate width + ea extension width):
AI/PI/PD have no ea extension word (`pc += 4` for `.B`/`.W`, `pc += 6`
for `.L`); DI/IX/AW have exactly one 16-bit ea extension word
(`pc += 6` for `.B`/`.W`, `pc += 8` for `.L`); AL has a 32-bit ea
extension (`pc += 8` for `.B`/`.W`, `pc += 10` for `.L`).

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same twenty-one values before writing any test code:
zero hits — no pre-existing regression tests required updating.
