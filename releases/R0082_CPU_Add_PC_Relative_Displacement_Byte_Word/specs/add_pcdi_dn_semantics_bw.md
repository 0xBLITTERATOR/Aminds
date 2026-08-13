# Technical Specification — ADD.B/W (d16,PC),Dn Semantics
Release: R0082_CPU_Add_PC_Relative_Displacement_Byte_Word

## Objective
Derive the byte/word second wave for ADD's own PC-Relative
Displacement mechanism, mirroring R0061's/R0077's own analogous waves,
closing ADD's own PC-Relative Displacement matrix completely at every
size — its own only direction.

## Encoding

```
ADD.B (d16,PC),Dn: 1101 DDD 000 111 010   <ext word>
ADD.W (d16,PC),Dn: 1101 DDD 001 111 010   <ext word>
```

There is no write-direction pair: real MC68000 hardware forbids
PC-relative addressing as a destination `<ea>` for any instruction,
confirmed at R0081 and unchanged here.

## Same MASK shape as R0081, opmode substitution only

`AM_CPU_OPCODE_ADD_B_PCDI_DN_MASK`/`ADD_W_PCDI_DN_MASK` are both
`0xF1FF`, identical to R0081's own `.L`-size mask. Only the opmode
field's own top nibble changes: `000`=byte, `001`=word (vs `010`=long,
R0081).

Derivation, by direct bit construction: the base pattern (class `1101`,
Dn/opmode zeroed, ea-mode `111`, sub-mode `010`) is `0xD03A`. `MATCH =
0xD03A + (opmode_value * 0x40)`:

```
ADD_B_PCDI_DN_MATCH = 0xD03A + (0 * 0x40) = 0xD03A
ADD_W_PCDI_DN_MATCH = 0xD03A + (1 * 0x40) = 0xD07A
```

Cross-checked against R0081's own `0xD0BA` (opmode `010` = `2 * 0x40 =
0x80`; `0xD03A + 0x80 = 0xD0BA`, matches) and against MOVE's own
byte/word PC-relative-displacement finding (`AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH
= 0x103A`, `AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH = 0x303A`, the identical
opmode-substitution step at the MOVE mnemonic boundary). Verified via
direct bit construction and cross-checked against the cached Musashi
opcode-table source (the general `add 8/16 er .` catch-all rows,
allowed-ea legend includes lowercase `d` for PC-relative displacement
at both sizes too).

## Base formula: reused unchanged from R0081's own `.L` finding

`(cpu->pc + 2) + sign_extend(displacement)`. No `read_address_register`
call at any size — the base is the program counter itself.

## Genuine narrow reads, not a wider operation masked down

Re-confirmed via Musashi's own C decode logic that both forms use
direct `m68ki_read_8`/`_16` operations at the effective address.

## CCR

R0013's own byte/word ADD formula reused unchanged, re-confirmed via
one representative overflow quadrant per size.

## PC advancement

`pc += 4` at every size, identical to R0081's own `.L` finding.

## Fallible Memory operations

TWO per size (extension word, then the narrow effective-address
read) — identical shape to R0081's own `.L`-size finding.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect/postincrement/predecrement/displacement/indexed/
absolute-short/absolute-long/pcdi-`.L`/Dn,Dn rows (different ea-mode,
sub-mode, or opmode), plus this Release's own two new sibling rows
against one another.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 81st consecutive
Release. ADR-0005/ADR-0007 unaffected, same reasoning as R0077's own
doc comment.

## MILESTONE

WITH THIS RELEASE, ADD's own PC-Relative Displacement mechanism is
100% COMPLETE — all three sizes, its own ONLY direction — the EIGHTH
ADD addressing-mode mechanism to reach full completion.

## What remains deferred

`ADD.L (d8,PC,Xn),Dn` (PC-relative Indexed, the ninth mechanism);
Immediate addressing (the tenth mechanism); every other addressing
mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR.
