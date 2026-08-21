# Technical Specification — SUBI Address Semantics
Release: R0270_CPU_Subi_Address

## Objective
Derive the encoding and CCR effects of `SUBI.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding: the same offset ladder, applied to SUBI's own Dn-form base

SUBI's own Dn-only forms (R0266, `0x0400`/`0x0440`/`0x0480`) already
fix mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established (reused unchanged by ADDI's own
R0269) gives every memory form directly: AI=`+0x10`, PI=`+0x18`,
PD=`+0x20`, DI=`+0x28`, IX=`+0x30`, then mode=`111`: AW=`+0x38`,
AL=`+0x39`. `MASK=0xFFFF` for AW/AL, matching CLR's/NOT's own R0264,
CMPI's own R0267, and ADDI's own R0269 precedent.

```
SUBI.B (An): MASK 0xFFF8, MATCH 0x0410   (remaining six forms per size
use the offset ladder above)
```

## The write-back question: a pure composition, not a new mechanism

Like ADDI's own memory forms (R0269) and unlike CMPI's own memory
forms (R0267, which compute `<ea> - immediate` purely for flags and
never store), SUBI's own memory forms GENUINELY WRITE BACK — the
result of `<ea> - immediate` replaces the destination's own prior
value. This Release composes the same three already-proven mechanisms
R0269 composed for ADDI, substituted with SUBI's own subtraction
shape:

1. **CMPI's own R0267 extension-word ordering**: the immediate operand
   is always fetched first, right after the opcode word, with any
   addressing-mode extension word following it. A property of the
   immediate-group opcode FORMAT itself, not of any specific
   mnemonic's own compute step — re-confirmed to apply unchanged here,
   not re-derived from scratch, exactly as it was re-confirmed for
   ADDI's own R0269.
2. **SUB's own R0059-era memory-destination read-modify-write idiom**
   (e.g. `handle_sub_l_dn_ai`'s own sibling forms): read the
   destination, compute the difference, write the result back to the
   SAME address, with each fallible step (read, then write) returning
   early and leaving the CPU AND memory completely untouched on its
   own failure. SUBI's own memory forms follow this exact shape,
   substituting the immediate operand for what was previously a second
   register.
3. **SUBI's own Dn-only CCR formula** (R0266): N/Z/V/C from the full
   subtract, X mirrors C exactly, borrow via `is_borrow = a < b`,
   overflow via `is_overflow = (a ^ b) & (a ^ result) & MASK` — the
   mirror image of ADDI's own addition-shaped
   `~(a ^ b) & (a ^ result)` formula (no inversion, since subtraction
   overflow occurs when the operands' signs differ AND the result's
   sign differs from the minuend's, not when they agree). Unchanged
   from the Dn-only forms — only the destination changed from a
   register to a memory location.

No genuinely new architectural question exists in this composition:
each of the three pieces was independently proven before this
Release (the same conclusion R0269's own spec reached for ADDI), and
combining them required no new derivation, only confirming that none
of the three pieces' own assumptions conflict with the other two
(they do not — the extension-word ordering constrains where bytes are
read FROM, the read-modify-write idiom constrains HOW the destination
is touched, and the CCR formula constrains what flags result; none of
the three make any claim about the other two).

## PC advancement

Per form (opcode word + immediate width + ea extension width):
AI/PI/PD have no ea extension word (`pc += 4` for `.B`/`.W`, `pc += 6`
for `.L`); DI/IX/AW have exactly one 16-bit ea extension word
(`pc += 6` for `.B`/`.W`, `pc += 8` for `.L`); AL has a 32-bit ea
extension (`pc += 8` for `.B`/`.W`, `pc += 10` for `.L`) — identical
shape to CMPI's own R0267 and ADDI's own R0269 PC-advancement table.

## Same-register postincrement/predecrement ordering: reused, not re-derived

For `SUBI.L #imm,(A0)+`, the address-register side effect
(postincrement by the destination's own width) happens AFTER the
write succeeds, matching SUB's own already-established convention and
ADDI's own R0269 precedent. SUBI's own memory forms have no SECOND
register operand, so there is no "does the compute use the pre- or
post-adjusted value" question to answer — the destination address and
the address-register side-effect target are always the same register,
with the side effect applied strictly after the read-modify-write
completes.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same twenty-one values before writing any test code:
zero hits — no pre-existing regression tests required updating.

## Transformed-handler verification, per R0267's own and R0269's own lesson

Rather than hand-write 21 near-identical handlers from scratch, this
Release derived them by a mechanical, scripted transformation of
R0269's own already-frozen, already-tested `handle_addi_*` source
(add → subtract, carry → borrow, overflow formula un-inverted). This
is a stricter form of the "generate, then verify by reading" discipline
R0267's own Release Document first established after catching a
generator-script structural bug, and R0269's own Release Document
applied proactively even with no known bug present: the transformation
script asserted the absence of leftover ADD-shaped tokens (`is_carry`,
`~(a ^ b)`, `handle_addi_`) across its own output before the result
was ever spliced into `am_cpu.c`, and a representative sample (AI,
AW) was read directly afterward to confirm structurally clean `if`-
block boundaries survived the transformation intact.
