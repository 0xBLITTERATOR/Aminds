# Technical Specification — ADD.B/W (d8,An,Xn),Dn / Dn,(d8,An,Xn) Semantics
Release: R0074_CPU_Add_Indexed_Byte_Word

## Objective
Derive the byte/word second wave for BOTH directions of ADD's own
Indexed mechanism, mirroring R0061's/R0065's/R0068's/R0071's own
analogous byte/word waves for the prior four mechanisms. Since Indexed
has no auto-modify side effect at all, neither A7 byte-size exception
applies here, for either the base or index register — confirmed
explicitly, not silently omitted.

## Encoding

```
ADD.B (d8,An,Xn),Dn: 1101 DDD 000 110 AAA  <ext word>
ADD.W (d8,An,Xn),Dn: 1101 DDD 001 110 AAA  <ext word>
ADD.B Dn,(d8,An,Xn): 1101 SSS 100 110 AAA  <ext word>
ADD.W Dn,(d8,An,Xn): 1101 SSS 101 110 AAA  <ext word>
```

## Same MASK shape, opmode substitution onto the already-proven
ea-mode-110 field

`AM_CPU_OPCODE_ADD_B_IX_DN_MASK`/`ADD_W_IX_DN_MASK`/`ADD_B_DN_IX_MASK`/
`ADD_W_DN_IX_MASK` = `0xF1F8` (unchanged). MATCH values derived by the
same `+0x20` ea-mode step R0072/R0073 already used, applied to R0061's/
R0062's own byte/word plain-indirect matches:

- `ADD_B_IX_DN_MATCH = 0xD030` (from R0061's own `0xD010`)
- `ADD_W_IX_DN_MATCH = 0xD070` (from R0061's own `0xD050`)
- `ADD_B_DN_IX_MATCH = 0xD130` (from R0062's own `0xD110`)
- `ADD_W_DN_IX_MATCH = 0xD170` (from R0062's own `0xD150`)

Verified via direct bit construction and cross-checked against the
cached Musashi opcode-table source (`add 8/16 er .` / `add 8/16 re .`,
allowed-ea legend including `X` for `(d8,An,Xn)` at both sizes, both
directions).

## No A7 exception at either size, for either register role

Confirmed explicitly (not silently omitted): Indexed addressing has no
auto-modify side effect at all, so neither the postincrement (R0065)
nor the predecrement (R0068) A7 byte-size exception applies here.
Every A7-as-base and A7-as-index test at either size confirms usp/ssp
are read but never modified — the same "unaffected" outcome already
established at `.L` size (R0072/R0073), now re-confirmed at the
narrower widths.

## Genuine narrow reads/writes, re-confirmed

Via Musashi's own C decode logic: the fetched/written value at both
byte and word size is a direct `m68ki_read_8`/`write_8` (or `_16`) at
the three-term-sum effective address — NOT a wider operation masked
down, mirroring R0061's/R0062's own byte/word finding for plain
indirect exactly.

## Ordering (write direction only): unchanged from R0073's own finding

The brief extension word is read FIRST (at `pc+2`), then the
read-modify-write happens at the resulting effective address — THREE
fallible Memory operations per size (extension word, destination read,
destination write), identical shape to R0073's own `.L`-size finding.

## CCR

R0013's own byte/word ADD formula reused unchanged at both sizes,
re-confirmed via a four-quadrant boundary matrix per size.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word) at every
size.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement/displacement byte/word rows and
indexed `.L` rows (different ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 72nd and 73rd
consecutive Releases (one count per direction, read then write).

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Indexed mechanism is 100% COMPLETE at all
three sizes, both directions — the FIFTH ADD addressing-mode mechanism
(after plain Address Register Indirect, Postincrement, Predecrement,
and Displacement) to reach that state at every size it supports,
closing out ADD's own addressing-mode surface HALFWAY (five of ten
total mechanisms) at every size each supports.

## What remains deferred

Absolute short; absolute long; PC-relative displacement/indexed
(read-only); immediate (read-only) — all living in mode-111's own
DIFFERENT sub-selector scheme, to be re-derived fresh, not assumed to
follow the simple `mode_value * 8` rule that governed modes 2-6;
SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR.
