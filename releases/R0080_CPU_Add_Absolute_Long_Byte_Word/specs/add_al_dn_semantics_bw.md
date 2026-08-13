# Technical Specification — ADD.B/W (xxx).L,Dn / Dn,(xxx).L Semantics
Release: R0080_CPU_Add_Absolute_Long_Byte_Word

## Objective
Derive the byte/word second wave for ADD's own Absolute Long
mechanism, mirroring R0077's own analogous wave for Absolute Short,
closing ADD's own Absolute Long matrix completely at every size.

## Resolving the open question: is this a real, distinct mechanism?

Before deriving any encoding, Gate 0 checked the cached Musashi
opcode-table source directly (`m68k_in.c`) rather than reasoning from
first principles about whether byte/word Absolute Long would be
"redundant" with Absolute Short. The general read-direction rows:

```
add  8  er  .  1101...000......  A+-DXWLdxI
add 16  er  .  1101...001......  A+-DXWLdxI
```

and write-direction rows:

```
add  8  re  .  1101...100......  A+-DXWL...
add 16  re  .  1101...101......  A+-DXWL...
```

all list `L` (absolute long) as a legal ea class independently of `W`
(absolute short), at both byte and word operand sizes, in both
directions. Real MC68000 hardware genuinely encodes `ADD.B (xxx).L,Dn`
distinctly from `ADD.B (xxx).W,Dn` — the operand width (byte/word/
long) and the address-field width (16-bit sign-extended vs. 32-bit
direct) are orthogonal, independently-encoded choices. This confirms
R0080 is necessary, not a skippable redundancy.

## Encoding

```
ADD.B (xxx).L,Dn: 1101 DDD 000 111 001   <ext words>
ADD.W (xxx).L,Dn: 1101 DDD 001 111 001   <ext words>
ADD.B Dn,(xxx).L:  1101 SSS 100 111 001   <ext words>
ADD.W Dn,(xxx).L:  1101 SSS 101 111 001   <ext words>
```

## Same MASK shape as R0078/R0079, opmode substitution only

`AM_CPU_OPCODE_ADD_B_AL_DN_MASK`/`ADD_W_AL_DN_MASK`/
`ADD_B_DN_AL_MASK`/`ADD_W_DN_AL_MASK` are all `0xF1FF`, identical to
R0078's/R0079's own `.L`-size masks. Only the opmode field's own top
nibble changes: `000`=byte-read, `001`=word-read (vs `010`=long-read,
R0078), `100`=byte-write, `101`=word-write (vs `110`=long-write,
R0079).

Derivation, by direct bit construction: the base pattern (class `1101`,
Dn/opmode zeroed, ea-mode `111`, sub-mode `001`) is `0xD039`. The
opmode field occupies bits 8-6 (weight `0x40` per step). `MATCH =
0xD039 + (opmode_value * 0x40)`:

```
ADD_B_AL_DN_MATCH = 0xD039 + (0 * 0x40) = 0xD039
ADD_W_AL_DN_MATCH = 0xD039 + (1 * 0x40) = 0xD079
ADD_B_DN_AL_MATCH = 0xD039 + (4 * 0x40) = 0xD139
ADD_W_DN_AL_MATCH = 0xD039 + (5 * 0x40) = 0xD179
```

Cross-checked against R0078's own `0xD0B9` (opmode `010` = `0x80`;
`0xD039 + 0x80 = 0xD0B9`, matches) and R0079's own `0xD1B9` (opmode
`110` = `0x180`; `0xD039 + 0x180 = 0xD1B9`, matches) — the same
`0x40`-per-opmode-step rule already re-confirmed at R0077, now holding
identically at a THIRD ea-mode/sub-mode combination.

## No register operand at all, at either size, in either direction

Re-confirmed explicitly (not silently omitted): Absolute Long's own
defining fact — a single 32-bit `am_memory_read32` call at `pc+2`
directly IS the effective address, with no register read whatsoever —
is size-independent by construction, exactly as R0077 already
confirmed for Absolute Short.

## Genuine narrow reads/writes, not a wider operation masked down

Re-confirmed via Musashi's own C decode logic that all four forms use
direct `m68ki_read_8`/`_16` (or `_write_8`/`_16`) operations at the
effective address.

## CCR

R0013's own byte/word ADD formula reused unchanged, re-confirmed via
one representative overflow quadrant per size (per the project's own
established byte/word-wave economy).

## PC advancement

`pc += 6` at every size, identical to R0078's/R0079's own `.L`
finding — the FIRST ADD byte/word wave to advance by 6 rather than 4.

## Fallible Memory operations

Read direction: TWO (address word, then the narrow effective-address
read). Write direction: THREE (address word, destination read,
destination write) — identical shapes to R0078's/R0079's own `.L`-size
findings.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect/postincrement/predecrement/displacement/indexed/
absolute-short/absolute-long-`.L`/Dn,Dn rows (different ea-mode,
sub-mode, or opmode), plus each of this Release's own four new sibling
rows against one another.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 79th consecutive
Release. ADR-0005/ADR-0007 unaffected, same reasoning as R0077's own
doc comment.

## MILESTONE

WITH THIS RELEASE, ADD's own Absolute Long mechanism is 100% COMPLETE
at all three sizes, both directions — the SEVENTH ADD addressing-mode
mechanism to reach that state at every size it supports.

## What remains deferred

PC-relative displacement/indexed, immediate (the remaining three
mode-111 sub-forms); every other addressing mode for ADD; SUB/CMP/AND/
OR/EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR.
