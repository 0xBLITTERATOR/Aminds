# Technical Specification — ORI Address Semantics
Release: R0272_CPU_Ori_Address

## Objective
Derive the encoding and CCR effects of `ORI.B/.W/.L <ea>` across all
seven legal data-alterable addressing forms precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding: the same offset ladder, applied to ORI's own Dn-form base

ORI's own Dn-only forms (R0266, `0x0000`/`0x0040`/`0x0080`) already fix
mode=`000`. Substituting the SAME `+0x008`-per-mode offset ladder
R0261's own MOVEA first established (reused unchanged by ADDI's,
SUBI's, and ANDI's own R0269/R0270/R0271) gives every memory form
directly: AI=`+0x10`, PI=`+0x18`, PD=`+0x20`, DI=`+0x28`, IX=`+0x30`,
then mode=`111`: AW=`+0x38`, AL=`+0x39`. `MASK=0xFFFF` for AW/AL,
matching every prior memory-form Release's precedent.

```
ORI.B (An): MASK 0xFFF8, MATCH 0x0010   (remaining six forms per size
use the offset ladder above)
```

## Collision check against ORI's own already-frozen CCR form

`AM_CPU_OPCODE_ORI_B_CCR_MATCH` (R0268) is `0x003C` — register field
`100` at mode `111`. This Release's own AW form occupies register
field `000` (`0x0038`), and AL occupies `001` (`0x0039`) — both fully
distinct from the CCR form's own `100` slot. Confirmed by direct
bit-level inspection, the identical check ANDI's own R0271 performed
for its own CCR form.

## Collision check against the `0x0000` top-byte's own low-value literals

ORI's own Dn-only form base (`0x0000`) sits at the same top byte
already flagged for literal-value ambiguity in R0266's own history
(a raw `0x0000` grep hit many unrelated data-value literals). This
Release's own new MATCH values (`0x0010`-`0x00B9`) are non-zero and
therefore less prone to that specific ambiguity, but two grep hits
still surfaced in unrelated files (`test_cpu_ext.c`, `test_cpu_swap.c`,
both mentioning `0x0078` in a comment describing an unrelated EXT/SWAP
test's own data value, not an opcode). Resolved definitively by the
full `verify` run showing zero regressions — the same empirical
resolution method R0266's own ambiguity used, applied again here
since two independent Releases have now hit variants of the same
"low hex value coincidentally resembles both an opcode and a data
literal" pattern.

## The write-back question: identical composition to ANDI's own R0271

Like ANDI's own memory forms (R0271) and unlike CMPI's own memory
forms (R0267, read-only), ORI's own memory forms GENUINELY WRITE
BACK — the result of `<ea> | immediate` replaces the destination's own
prior value. This Release composes the identical three mechanism
categories R0271 composed for ANDI, with `|` substituted for `&`:

1. **CMPI's own R0267 extension-word ordering**: unchanged, reused
   verbatim.
2. **OR's own memory-destination read-modify-write idiom**: read the
   destination, compute the bitwise OR, write the result back to the
   SAME address, with each fallible step (read, then write) returning
   early and leaving the CPU AND memory completely untouched on its
   own failure.
3. **ORI's own Dn-only CCR formula** (R0266): N/Z from the result, V/C
   UNCONDITIONALLY CLEARED, X UNTOUCHED — the identical simplified
   shape ANDI's own memory forms already re-proved at R0271.

## PC advancement

Identical to ADDI's/SUBI's/ANDI's own R0269/R0270/R0271 table.

## Proactive collision checks: source tree and test tree both clean

`grep`'d the entire header/source tree for all twenty-one new MATCH
values before writing any code: zero hits. `grep`'d the entire test
tree for the same twenty-one values before writing any test code:
two hits, both confirmed harmless data-value-literal comment mentions
(see above) — no pre-existing regression tests required updating.

## Transformed-handler verification

As with ANDI's own R0271, these 21 handlers were derived by a
mechanical, scripted transformation of ANDI's own already-frozen
`handle_andi_*` source: bitwise OR substituted for bitwise AND
(`a & b` → `a | b`), with the already-simplified CCR block (no
carry/overflow logic) carried over unchanged. The transformation
script asserted the absence of leftover `handle_andi_` tokens and the
absence of `a & b` across its own output before the result was ever
spliced into `am_cpu.c`.
