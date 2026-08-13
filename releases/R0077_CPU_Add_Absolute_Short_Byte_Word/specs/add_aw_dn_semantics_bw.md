# Technical Specification — ADD.B/W (xxx).W,Dn / Dn,(xxx).W Semantics
Release: R0077_CPU_Add_Absolute_Short_Byte_Word

## Objective
Derive the byte/word second wave for ADD's own Absolute Short
mechanism, mirroring R0061's/R0065's/R0068's/R0071's/R0074's own
analogous waves for the prior five mechanisms, closing ADD's own
Absolute Short matrix completely at every size.

## Encoding

```
ADD.B (xxx).W,Dn: 1101 DDD 000 111 000   <ext word>
ADD.W (xxx).W,Dn: 1101 DDD 001 111 000   <ext word>
ADD.B Dn,(xxx).W:  1101 SSS 100 111 000   <ext word>
ADD.W Dn,(xxx).W:  1101 SSS 101 111 000   <ext word>
```

## Same MASK shape as R0075/R0076, opmode substitution only

`AM_CPU_OPCODE_ADD_B_AW_DN_MASK`/`ADD_W_AW_DN_MASK`/
`ADD_B_DN_AW_MASK`/`ADD_W_DN_AW_MASK` are all `0xF1FF`, identical to
R0075's/R0076's own `.L`-size masks. Only the opmode field's own top
nibble changes: `000`=byte-read, `001`=word-read (vs `010`=long-read,
R0075), `100`=byte-write, `101`=word-write (vs `110`=long-write,
R0076).

Derivation, by direct bit construction: the base pattern (class `1101`,
Dn/opmode zeroed, ea-mode `111`, sub-mode `000`) is `0xD038`. The
opmode field occupies bits 8-6 (weight `0x40` per step). `MATCH =
0xD038 + (opmode_value * 0x40)`:

```
ADD_B_AW_DN_MATCH = 0xD038 + (0 * 0x40) = 0xD038
ADD_W_AW_DN_MATCH = 0xD038 + (1 * 0x40) = 0xD078
ADD_B_DN_AW_MATCH = 0xD038 + (4 * 0x40) = 0xD138
ADD_W_DN_AW_MATCH = 0xD038 + (5 * 0x40) = 0xD178
```

Cross-checked two ways: (1) against R0075's own `0xD0B8` (opmode `010`
= `2 * 0x40 = 0x80`; `0xD038 + 0x80 = 0xD0B8`, matches) and R0076's own
`0xD1B8` (opmode `110` = `6 * 0x40 = 0x180`; `0xD038 + 0x180 = 0xD1B8`,
matches); (2) independently, against R0061's own byte/word plain-
indirect finding at a DIFFERENT ea-mode (`ADD_B_AI_DN_MATCH = 0xD010`,
`ADD_W_AI_DN_MATCH = 0xD050`, derived from R0059's own `0xD090` by the
same `-0x80`/`-0x40` opmode arithmetic) — the same `0x40`-per-opmode-
step rule holds at a structurally unrelated ea-mode, confirming it is
a property of the opmode field itself, not specific to mode 111.
Verified via direct bit construction and cross-checked against the
cached Musashi opcode-table source (the general `add 8/16 er .` /
`add 8/16 re .` catch-all rows, allowed-ea legend includes `W` for
absolute short at both sizes, both directions).

## No register operand at all, at either size, in either direction

Re-confirmed explicitly (not silently omitted, per the project's own
established discipline): Absolute Short's own defining fact — the
extension word, sign-extended, directly IS the effective address, with
no register read whatsoever — is size-independent by construction.
There was never a register to begin with, so no A7 exception of any
kind (postincrement's, predecrement's, or any other) is even a
candidate here, at any size. Confirmed via dedicated tests showing
every A register, including A7 (usp/ssp), is completely untouched at
both narrow sizes.

## Genuine narrow reads/writes, not a wider operation masked down

Re-confirmed, not assumed, via Musashi's own C decode logic that all
four forms use direct `m68ki_read_8`/`_16` (or `_write_8`/`_16`)
operations at the effective address, mirroring R0061's/R0062's own
already-established finding for plain indirect.

## CCR

R0013's own byte/word ADD formula reused unchanged, re-confirmed via
one representative overflow quadrant per size (per the project's own
established byte/word-wave economy — the full four-quadrant matrix
already lives at R0075's/R0076's own `.L`-establishing releases).

## PC advancement

`pc += 4` at every size, identical to R0075's/R0076's own `.L`
finding.

## Fallible Memory operations

Read direction: TWO (extension word, then the narrow effective-address
read). Write direction: THREE (extension word, destination read,
destination write) — identical shapes to R0075's/R0076's own `.L`-size
findings.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect/postincrement/predecrement/displacement/indexed/
absolute-short-`.L`/Dn,Dn rows (different ea-mode or opmode), plus each
of this Release's own four new sibling rows against one another.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 76th consecutive
Release. ADR-0005/ADR-0007 unaffected, same reasoning as R0075's/
R0076's own doc comments.

## MILESTONE

WITH THIS RELEASE (this pair of pairs), ADD's own Absolute Short
mechanism is 100% COMPLETE at all three sizes, both directions — the
SIXTH ADD addressing-mode mechanism to reach that state at every size
it supports.

## What remains deferred

Absolute long, PC-relative displacement/indexed, immediate (the
remaining four mode-111 sub-forms); every other addressing mode for
ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR.
