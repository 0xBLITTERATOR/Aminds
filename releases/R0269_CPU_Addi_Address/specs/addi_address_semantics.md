# Technical Specification — ADDI Address Semantics
Release: R0269_CPU_Addi_Address

## Objective
Derive the encoding and CCR effects of `ADDI.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding: the same offset ladder, applied to ADDI's own Dn-form base

ADDI's own Dn-only forms (R0266, `0x0600`/`0x0640`/`0x0680`) already
fix mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established gives every memory form directly:
AI=`+0x10`, PI=`+0x18`, PD=`+0x20`, DI=`+0x28`, IX=`+0x30`, then
mode=`111`: AW=`+0x38`, AL=`+0x39`. `MASK=0xFFFF` for AW/AL, matching
CLR's/NOT's own R0264 and CMPI's own R0267 precedent.

```
ADDI.B (An): MASK 0xFFF8, MATCH 0x0610   (remaining six forms per size
use the offset ladder above)
```

## The write-back question: a pure composition, not a new mechanism

Unlike CMPI's own memory forms (R0267), which compute `<ea> -
immediate` purely for flags and never store, ADDI's own memory forms
GENUINELY WRITE BACK — the result of `<ea> + immediate` replaces the
destination's own prior value. This is the first Release to combine
two previously-separate proven mechanisms:

1. **CMPI's own R0267 extension-word ordering**: the immediate operand
   is always fetched first, right after the opcode word, with any
   addressing-mode extension word following it. This is a property of
   the immediate-group opcode FORMAT itself, not of any specific
   mnemonic's own compute step — it was re-confirmed to apply
   unchanged here, not re-derived from scratch, since the format
   guarantee does not depend on what the instruction does with the
   fetched values afterward.
2. **ADD's own R0059-era memory-destination read-modify-write idiom**
   (e.g. `handle_add_l_dn_ai`): read the destination, compute the sum,
   write the result back to the SAME address, with each fallible
   step (read, then write) returning early and leaving the CPU AND
   memory completely untouched on its own failure. ADDI's own memory
   forms follow this exact shape, substituting the immediate operand
   for what was previously a second register.
3. **ADDI's own Dn-only CCR formula** (R0266): N/Z/V/C from the full
   add, X mirrors C exactly. Unchanged — only the destination changed
   from a register to a memory location.

No genuinely new architectural question exists in this composition:
each of the three pieces was independently proven before this
Release, and combining them required no new derivation, only
confirming that none of the three pieces' own assumptions conflict
with the other two (they do not — the extension-word ordering
constrains where bytes are read FROM, the read-modify-write idiom
constrains HOW the destination is touched, and the CCR formula
constrains what flags result; none of the three make any claim about
the other two).

## PC advancement

Per form (opcode word + immediate width + ea extension width):
AI/PI/PD have no ea extension word (`pc += 4` for `.B`/`.W`, `pc += 6`
for `.L`); DI/IX/AW have exactly one 16-bit ea extension word
(`pc += 6` for `.B`/`.W`, `pc += 8` for `.L`); AL has a 32-bit ea
extension (`pc += 8` for `.B`/`.W`, `pc += 10` for `.L`) — identical
shape to CMPI's own R0267 PC-advancement table.

## Same-register postincrement/predecrement ordering: reused, not re-derived

For `ADDI.L #imm,(A0)+`, the address-register side effect (postincrement
by the destination's own width) happens AFTER the write succeeds,
matching ADD's own already-established convention from
`handle_add_l_dn_pi`. Since ADDI's own memory forms have no SECOND
register operand (unlike ADDA's own same-register source/destination
question from R0262), there is no analogous "does the accumulate use
the pre- or post-adjusted value" question to answer here — the
destination address and the address-register side-effect target are
always the same register, with the side effect applied strictly after
the read-modify-write completes.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same twenty-one values before writing any test code:
zero hits — no pre-existing regression tests required updating.

## Generated-handler verification, per R0267's own lesson

R0267's own Release Document records a generator-script bug (an
incorrectly interleaved `if` block for the register-field-free AW/AL
forms) caught only by reading the generated C source directly before
compiling. That lesson was applied proactively here: a representative
sample of this Release's own 21 generated handlers (AI, PI, AW, AL,
and DI — chosen to cover the no-extension-word, register-side-effect,
register-field-free, and ea-extension-word-bearing cases respectively)
was read directly before wiring any table row, confirming clean `if`-
block structure and correct extension-word ordering in each.
