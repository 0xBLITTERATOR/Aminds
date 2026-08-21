# Technical Specification — ANDI Address Semantics
Release: R0271_CPU_Andi_Address

## Objective
Derive the encoding and CCR effects of `ANDI.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding: the same offset ladder, applied to ANDI's own Dn-form base

ANDI's own Dn-only forms (R0266, `0x0200`/`0x0240`/`0x0280`) already
fix mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established (reused unchanged by ADDI's own
R0269 and SUBI's own R0270) gives every memory form directly:
AI=`+0x10`, PI=`+0x18`, PD=`+0x20`, DI=`+0x28`, IX=`+0x30`, then
mode=`111`: AW=`+0x38`, AL=`+0x39`. `MASK=0xFFFF` for AW/AL, matching
CLR's/NOT's own R0264, CMPI's own R0267, and ADDI's/SUBI's own
R0269/R0270 precedent.

```
ANDI.B (An): MASK 0xFFF8, MATCH 0x0210   (remaining six forms per size
use the offset ladder above)
```

## Collision check against ANDI's own already-frozen CCR form

`AM_CPU_OPCODE_ANDI_B_CCR_MATCH` (R0268) is `0x023C` — bits 2-0
(register field) = `100`, at mode `111`. This Release's own AW form
occupies register field `000` at mode `111` (`0x0238`), and AL
occupies `001` (`0x0239`) — both fully distinct from the CCR form's
own `100` slot. No collision, confirmed by direct bit-level inspection
before writing any code (not merely by grep, since register-field
values are numerically close).

## The write-back question: a pure composition, simpler than ADDI/SUBI

Like ADDI's and SUBI's own memory forms (R0269/R0270) and unlike
CMPI's own memory forms (R0267, read-only), ANDI's own memory forms
GENUINELY WRITE BACK — the result of `<ea> & immediate` replaces the
destination's own prior value. This Release composes the same three
already-proven mechanism categories R0269/R0270 composed, but the
THIRD piece (the CCR formula) is strictly simpler here:

1. **CMPI's own R0267 extension-word ordering**: unchanged, reused
   verbatim.
2. **AND's own memory-destination read-modify-write idiom**: read the
   destination, compute the bitwise AND, write the result back to the
   SAME address, with each fallible step (read, then write) returning
   early and leaving the CPU AND memory completely untouched on its
   own failure.
3. **ANDI's own Dn-only CCR formula** (R0266, itself inherited from
   AND.L Dn,Dn's own R0016 formula): N/Z from the result, V/C
   UNCONDITIONALLY CLEARED, X UNTOUCHED. Unlike ADDI's/SUBI's own
   X-mirrors-C formula, there is no carry or overflow computation at
   all for a pure bitwise operation — the handler bodies are
   correspondingly shorter (no `is_carry`/`is_overflow` locals, no
   conditional flag-setting, just an unconditional clear of V and C
   after `set_nz_flags`).

## PC advancement

Identical to ADDI's/SUBI's own R0269/R0270 table: AI/PI/PD have no ea
extension word (`pc += 4` for `.B`/`.W`, `pc += 6` for `.L`); DI/IX/AW
have exactly one 16-bit ea extension word (`pc += 6` for `.B`/`.W`,
`pc += 8` for `.L`); AL has a 32-bit ea extension (`pc += 8` for
`.B`/`.W`, `pc += 10` for `.L`).

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits (beyond the deliberately
verified non-collision with the CCR form, above). `grep`'d the entire
test tree for the same twenty-one values before writing any test
code: zero hits — no pre-existing regression tests required updating.

## Transformed-handler verification

As with SUBI's own R0270, these 21 handlers were derived by a
mechanical, scripted transformation of R0269's own already-frozen
`handle_addi_*` source: bitwise AND substituted for addition, and the
entire carry/overflow computation and conditional flag-setting block
removed and replaced with an unconditional V/C clear (no X handling
at all). The transformation script asserted the absence of leftover
arithmetic-shaped tokens (`is_carry`, `is_overflow`, `AM_CPU_SR_X`,
`handle_addi_`) across its own output before the result was ever
spliced into `am_cpu.c`.
