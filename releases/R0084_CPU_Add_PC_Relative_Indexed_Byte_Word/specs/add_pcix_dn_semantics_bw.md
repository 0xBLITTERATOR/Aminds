# Technical Specification — ADD.B/W (d8,PC,Xn),Dn Semantics
Release: R0084_CPU_Add_PC_Relative_Indexed_Byte_Word

## Objective
Derive the byte/word second wave for ADD's own PC-Relative Indexed
mechanism, mirroring R0072's/R0082's own analogous waves, closing
ADD's own PC-Relative Indexed matrix completely at every size — its
own only direction.

## Encoding

```
ADD.B (d8,PC,Xn),Dn: 1101 DDD 000 111 011   <ext word>
ADD.W (d8,PC,Xn),Dn: 1101 DDD 001 111 011   <ext word>
```

There is no write-direction pair: real MC68000 hardware forbids
PC-relative addressing as a destination `<ea>` for any instruction,
confirmed at R0081/R0083 and unchanged here.

## Same MASK shape as R0083, opmode substitution only

`AM_CPU_OPCODE_ADD_B_PCIX_DN_MASK`/`ADD_W_PCIX_DN_MASK` are both
`0xF1FF`, identical to R0083's own `.L`-size mask. Only the opmode
field's own top nibble changes: `000`=byte, `001`=word (vs `010`=long,
R0083).

Derivation, by direct bit construction: the base pattern (class `1101`,
Dn/opmode zeroed, ea-mode `111`, sub-mode `011`) is `0xD03B`. `MATCH =
0xD03B + (opmode_value * 0x40)`:

```
ADD_B_PCIX_DN_MATCH = 0xD03B + (0 * 0x40) = 0xD03B
ADD_W_PCIX_DN_MATCH = 0xD03B + (1 * 0x40) = 0xD07B
```

Cross-checked against R0083's own `0xD0BB` (opmode `010` = `2 * 0x40 =
0x80`; `0xD03B + 0x80 = 0xD0BB`, matches) and against MOVE's own
byte/word PC-relative-indexed finding (`AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH
= 0x103B`, `AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH = 0x303B`, the identical
opmode-substitution step at the MOVE mnemonic boundary). Verified via
direct bit construction and cross-checked against the cached Musashi
opcode-table source (the general `add 8/16 er .` catch-all rows,
allowed-ea legend includes lowercase `x` for PC-relative indexed at
both sizes too).

## Base/index formula: reused unchanged from R0083's own `.L` finding

`(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
sign-extend(disp8)`. `read_address_register` is NOT called for the
base at any size, but IS still called for the INDEX role, exactly as
R0083's own `.L` finding already established.

## Genuine narrow reads, not a wider operation masked down

Re-confirmed via Musashi's own C decode logic that both forms use
direct `m68ki_read_8`/`_16` operations at the effective address.

## CCR

R0013's own byte/word ADD formula reused unchanged, re-confirmed via
one representative overflow quadrant per size.

## PC advancement

`pc += 4` at every size, identical to R0083's own `.L` finding.

## Fallible Memory operations

TWO per size (extension word, then the narrow effective-address
read) — identical shape to R0083's own `.L`-size finding.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect/postincrement/predecrement/displacement/indexed/
absolute-short/absolute-long/pcdi/pcix-`.L`/Dn,Dn rows (different
ea-mode, sub-mode, or opmode), plus this Release's own two new sibling
rows against one another.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 83rd consecutive
Release. ADR-0005/ADR-0007 unaffected, same reasoning as R0082's own
doc comment.

## MILESTONE

WITH THIS RELEASE, ADD's own PC-Relative Indexed mechanism is 100%
COMPLETE — all three sizes, its own ONLY direction — the NINTH ADD
addressing-mode mechanism to reach full completion. Only Immediate
addressing remains as ADD's own tenth and final mechanism.

## What remains deferred

Immediate addressing (the FINAL remaining ADD addressing-mode
sub-form); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's
own `<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR.
