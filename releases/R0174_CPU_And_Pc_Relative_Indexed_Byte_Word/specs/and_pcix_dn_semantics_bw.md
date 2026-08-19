# Technical Specification — AND.B/W (d8,PC,Xn),Dn Semantics
Release: R0174_CPU_And_Pc_Relative_Indexed_Byte_Word

## Objective
Derive PC-relative Indexed's own byte/word wave — its own only
direction, mirroring ADD's own R0084 establishment pattern at the
identical mechanism.

## Encoding

```
AND.B (d8,PC,Xn),Dn: 1100 DDD 000 111 011   <extension word>
AND.W (d8,PC,Xn),Dn: 1100 DDD 001 111 011   <extension word>
```

## Same MASK shape as R0173, opmode field substitution

`AM_CPU_OPCODE_AND_B_PCIX_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). Opmode field's own top nibble changes: `000`=byte,
`001`=word (vs `010`=long, R0173), ea-mode/sub-mode stay `111`/`011`.
`AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH = 0xC03B` (from R0173's own
`0xC0BB`, subtracting the `010` opmode's own `0x80` contribution).
`AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH = 0xC07B` (word's own `001`
contributes `0x40`). Verified via direct bit construction,
cross-checked against ADD's own identical opmode-substitution step
(`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B`,
`AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B`) and the cached Musashi
opcode-table source (the general `and 8/16 er .` catch-all rows,
allowed-ea legend includes lowercase `x` for PC-relative indexed at
both sizes too).

## Base/index formula: unchanged from R0173's own `.L` finding

`(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
sign-extend(disp8)`. `read_address_register` is NOT called for the
base at any size, but IS still called for the INDEX role, exactly as
R0173's own `.L` finding already established.

## Genuine narrow reads

Re-confirmed, not assumed, via Musashi's own C decode logic that the
fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
effective address), NOT a wider read masked down.

## CCR

R0019's own AND.B/W formula reused unchanged (N/Z data-dependent, V/C
unconditionally cleared, X untouched).

## PC advancement

`pc += 4` at every size, identical to R0173's own `.L` finding.

## Two sequential fallible Memory reads per size

Extension word, then the effective-address read — identical shape to
R0173's own `.L`-size finding.

## A7 aliasing

NOT APPLICABLE to the base at either size, same reason as R0173's own
`.L` finding, but CAN still be the index register, also unchanged.

## Only TWO new rows, not four

Since PC-relative Indexed has no write direction at any size
(confirmed at R0173), this byte/word wave has no write-direction
counterpart to also add — the same structural consequence already
established at R0172's own byte/word-would-be wave (which never
existed either, for the same reason).

## No adjacency hazard

Re-confirmed against AND's own plain-indirect/postincrement/
predecrement/displacement/indexed/absolute-short/absolute-long/pcdi/
pcix-`.L`/Dn,Dn rows (different ea-mode, sub-mode, or opmode) and
MULU.W's own opmode-011 shape.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 - the thirty-first consecutive
Release in AND's own fresh sub-streak (51st overall since R0123's own
ADR-0008). WITH THIS PAIR, AND's own PC-Relative Indexed mechanism is
100% COMPLETE - all three sizes, its own ONLY direction - the NINTH
AND addressing-mode mechanism to reach full completion.

## What remains deferred

Immediate addressing (the final remaining AND addressing-mode
sub-form); every other addressing mode for AND; OR/EOR's own `<ea>`
support; every other non-MOVE/non-ADD/non-SUB/non-CMP instruction
family's own addressing-mode support; JMP, JSR.
