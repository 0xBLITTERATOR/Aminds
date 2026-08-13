# Technical Specification — ADD.B/W (An),Dn Semantics
Release: R0061_CPU_Add_Address_Register_Indirect_Byte_Word

## Objective
Derive `ADD.B (An),Dn` / `ADD.W (An),Dn`'s encoding as R0059's own
byte/word second wave for the read direction, mirroring R0025->R0027's
own analogous pattern for MOVE.

## Encoding

```
ADD.B (An),Dn: 1101 DDD 000 010 AAA
ADD.W (An),Dn: 1101 DDD 001 010 AAA
```
No extension word.

## Same MASK shape, opmode changes from `010` to `000`/`001`

`AM_CPU_OPCODE_ADD_B_AI_DN_MASK = AM_CPU_OPCODE_ADD_W_AI_DN_MASK =
0xF1F8` — identical shape to every ADD row so far.
`AM_CPU_OPCODE_ADD_B_AI_DN_MATCH = 0xD010`,
`AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050`. Verified via direct bit
construction and cross-checked against Musashi's own opcode-table
rows:

```
add        8  er    .     1101...000......  A+-DXWLdxI  ...
add       16  er    .     1101...001......  A+-DXWLdxI  ...
```

## Re-confirmed, not assumed: a genuine narrow read, no new mechanism

Musashi's own C decode logic (`M68KMAKE_OP(add, 8, er, .)` /
`add, 16, er, .`) confirms the fetched value is read via a genuine
narrow read — `m68ki_read_8`/`m68ki_read_16` directly at the effective
address — NOT a wider read masked down (unlike R0058's own Immediate
byte form). This mirrors R0027's own byte/word finding for MOVE
exactly: `am_memory_read8`/`read16` already exist (R0027), and no A7
exception applies to Address Register Indirect at any width (R0025's
own finding, unaffected by mnemonic) — neither prior precedent's own
underlying need is present, so this Release introduces NOTHING new: a
combination of `read_address_register`, `am_memory_read8`/`read16`,
and R0013's own byte/word ADD CCR formula, none individually new.

## CCR

R0013's own ADD.B/W Dn,Dn formula (computed AT the narrower width) is
reused unchanged, with the second operand now Memory-sourced —
re-confirmed via a full four-quadrant boundary matrix per size, not
assumed to transfer from R0059's own `.L`-size finding.

## PC advancement

`pc += 2` (opcode word only), identical to R0059.

## No adjacency hazard

ADDA has no byte form at all (R0010's own finding); its word form
lives at opmode `011`, distinct from this Release's own `000`/`001`.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 56th consecutive
Release.

## What remains deferred

`ADD.B/W Dn,(An)` (write direction, read-modify-write at narrower
widths); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's
own `<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR.
