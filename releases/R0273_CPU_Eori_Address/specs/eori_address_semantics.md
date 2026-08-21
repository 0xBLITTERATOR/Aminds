# Technical Specification — EORI Address Semantics
Release: R0273_CPU_Eori_Address

## Objective
Derive the encoding and CCR effects of `EORI.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience"). This is the closing
Release of the five-mnemonic immediate memory-form effort
(ADDI/SUBI/ANDI/ORI/EORI) first opened at R0269.

## Encoding: the same offset ladder, applied to EORI's own Dn-form base

EORI's own Dn-only forms (R0266, `0x0A00`/`0x0A40`/`0x0A80`) already
fix mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established (reused unchanged by ADDI's,
SUBI's, ANDI's, and ORI's own R0269-R0272) gives every memory form
directly: AI=`+0x10`, PI=`+0x18`, PD=`+0x20`, DI=`+0x28`, IX=`+0x30`,
then mode=`111`: AW=`+0x38`, AL=`+0x39`. `MASK=0xFFFF` for AW/AL,
matching every prior memory-form Release's precedent.

```
EORI.B (An): MASK 0xFFF8, MATCH 0x0A10   (remaining six forms per size
use the offset ladder above)
```

## Collision check against EORI's own already-frozen CCR form

`AM_CPU_OPCODE_EORI_B_CCR_MATCH` (R0268) is `0x0A3C` — register field
`100` at mode `111`. This Release's own AW form occupies register
field `000` (`0x0A38`), and AL occupies `001` (`0x0A39`) — both fully
distinct from the CCR form's own `100` slot. Confirmed by direct
bit-level inspection, the identical check ANDI's and ORI's own
R0271/R0272 each performed for their own CCR forms.

## The write-back question: identical composition to ANDI's/ORI's own R0271/R0272

Like ANDI's and ORI's own memory forms (R0271/R0272) and unlike
CMPI's own memory forms (R0267, read-only), EORI's own memory forms
GENUINELY WRITE BACK — the result of `<ea> ^ immediate` replaces the
destination's own prior value. This Release composes the identical
three mechanism categories R0271/R0272 composed, with `^` substituted:

1. **CMPI's own R0267 extension-word ordering**: unchanged, reused
   verbatim.
2. **EOR's own memory-destination read-modify-write idiom**: read the
   destination, compute the bitwise XOR, write the result back to the
   SAME address, with each fallible step (read, then write) returning
   early and leaving the CPU AND memory completely untouched on its
   own failure.
3. **EORI's own Dn-only CCR formula** (R0266): N/Z from the result,
   V/C UNCONDITIONALLY CLEARED, X UNTOUCHED — the identical simplified
   shape ANDI's and ORI's own memory forms already re-proved.

## PC advancement

Identical to ADDI's/SUBI's/ANDI's/ORI's own R0269-R0272 table.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same twenty-one values before writing any test code:
zero hits — no pre-existing regression tests required updating. Unlike
ORI's own R0272 collision check, no textual data-literal false
positives surfaced here, since EORI's own `0x0A38`-`0x0AB9` value
range is far enough from commonly-used small data values (0x00-0xFF
range literals dominate elsewhere in the test tree) to avoid the
ambiguity R0266's and R0272's own histories both encountered.

## Transformed-handler verification, and closing the five-mnemonic effort

As with ORI's own R0272, these 21 handlers were derived by a
mechanical, scripted transformation of ORI's own already-frozen
`handle_ori_*` source: bitwise XOR substituted for bitwise OR
(`a | b` → `a ^ b`), with the already-simplified CCR block carried
over unchanged. The transformation script asserted the absence of
leftover `handle_ori_` tokens and the absence of `a | b` across its
own output before the result was ever spliced into `am_cpu.c`. With
this Release frozen, ADDI, SUBI, ANDI, ORI, and EORI all now have
complete addressing-mode parity between their own Dn-only and
seven-form memory-destination shapes — the five-Release family
initiated at R0269 is closed.
