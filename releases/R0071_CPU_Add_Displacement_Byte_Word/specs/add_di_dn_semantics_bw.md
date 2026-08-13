# Technical Specification — ADD.B/W (d16,An),Dn / Dn,(d16,An) Semantics
Release: R0071_CPU_Add_Displacement_Byte_Word

## Objective
Derive the byte/word second wave for BOTH directions of ADD's own
Displacement mechanism, mirroring R0065's/R0068's own analogous byte/
word waves for postincrement/predecrement. Since Displacement has no
auto-modify side effect at all, neither the postincrement nor the
predecrement A7 byte-size exception applies here — confirmed
explicitly, not silently omitted.

## Encoding

```
ADD.B (d16,An),Dn: 1101 DDD 000 101 AAA  <ext word>
ADD.W (d16,An),Dn: 1101 DDD 001 101 AAA  <ext word>
ADD.B Dn,(d16,An): 1101 SSS 100 101 AAA  <ext word>
ADD.W Dn,(d16,An): 1101 SSS 101 101 AAA  <ext word>
```

## Same MASK shape, opmode substitution onto the already-proven
ea-mode-101 field

`AM_CPU_OPCODE_ADD_B_DI_DN_MASK`/`ADD_W_DI_DN_MASK`/`ADD_B_DN_DI_MASK`/
`ADD_W_DN_DI_MASK` = `0xF1F8` (unchanged). MATCH values derived by the
same `+0x18` ea-mode step R0069/R0070 already used, applied to R0061's/
R0062's own byte/word plain-indirect matches:

- `ADD_B_DI_DN_MATCH = 0xD028` (from R0061's own `0xD010`)
- `ADD_W_DI_DN_MATCH = 0xD068` (from R0061's own `0xD050`)
- `ADD_B_DN_DI_MATCH = 0xD128` (from R0062's own `0xD110`)
- `ADD_W_DN_DI_MATCH = 0xD168` (from R0062's own `0xD150`)

Verified via direct bit construction and cross-checked against the
cached Musashi opcode-table source (`add 8/16 er .` / `add 8/16 re .`,
allowed-ea legend including `D` for `(d16,An)` at both sizes and both
directions).

## No A7 exception, at either size, either direction

Confirmed explicitly (not silently omitted): Displacement addressing
has no auto-modify side effect at all, so neither the postincrement
(R0065) nor the predecrement (R0068) A7 byte-size exception applies
here. Every A7-as-base test at either size confirms usp/ssp are read
but never modified — the same "unaffected" outcome already established
at `.L` size (R0069/R0070), now re-confirmed at the narrower widths.

## Genuine narrow reads/writes, re-confirmed

Via Musashi's own C decode logic: the fetched/written value at both
byte and word size is a direct `m68ki_read_8`/`write_8` (or `_16`) at
the extension-word-derived effective address — NOT a wider operation
masked down, mirroring R0061's/R0062's own byte/word finding for plain
indirect exactly.

## Ordering (write direction only): unchanged from R0070's own finding

The extension word is read FIRST (at `pc+2`), then the read-modify-
write happens at the resulting effective address — THREE fallible
Memory operations per size (extension word, destination read,
destination write), identical shape to R0070's own `.L`-size finding.

## CCR

R0013's own byte/word ADD formula reused unchanged at both sizes,
re-confirmed via a four-quadrant boundary matrix per size.

## PC advancement

`pc += 4` (opcode word + one 16-bit displacement extension word) at
every size.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement byte/word rows and displacement
`.L` rows (different ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 68th and 69th
consecutive Releases (one count per direction, read then write).

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Displacement mechanism is 100% COMPLETE
at all three sizes, both directions — the FOURTH ADD addressing-mode
mechanism (after plain Address Register Indirect, Postincrement, and
Predecrement) to reach that state.

## What remains deferred

Every other addressing mode for ADD (indexed, absolute short/long,
PC-relative, immediate); SUB/CMP/AND/OR/EOR's own `<ea>` support;
every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR.
