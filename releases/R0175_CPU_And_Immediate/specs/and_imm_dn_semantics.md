# Technical Specification — AND.L #imm,Dn Semantics
Release: R0175_CPU_And_Immediate

## Objective
Derive `AND.L #imm,Dn`'s encoding as the TENTH AND FINAL AND
addressing-mode mechanism — Immediate — mirroring MOVE's own R0057/
ADD's own R0085 establishment pattern, deliberately scoped to `.L`
size, read direction only (the ONLY direction this mechanism will
ever have).

## Encoding

```
AND.L #imm,Dn: 1100 DDD 010 111 100
               <32-bit immediate value, two 16-bit extension words>
```

## Same MASK shape as R0173/R0174, sub-mode increment continues

`AM_CPU_OPCODE_AND_L_IMM_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_AND_L_IMM_DN_MATCH = 0xC0BC` (from
R0173's own `0xC0BB`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, and AND mnemonic
boundaries). Verified via direct bit construction and cross-checked
against ADD's own actual `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`
and the cached Musashi opcode-table source (the general
`and 32 er .` catch-all row, allowed-ea legend including an uppercase
`I` - immediate as a legal source class; unlike every prior mode-111
sub-form, there is no dedicated named Musashi row for immediate at
all, since the general catch-all row already covers it).

## The key fact: reused directly from MOVE's own R0057/ADD's own R0085
finding

Immediate operands are NOT fetched via any effective-address
computation at all — the extension word(s) themselves ARE the
operand's own value, not an address to dereference. This is the FIRST
AND addressing-mode handler with only ONE fallible Memory operation
total (the value read itself), rather than the
extension-word-read-then-effective-address-read shape every prior AND
mode-111 sub-form has required.

A single `am_memory_read32` call at `cpu->pc + 2` reads the full
32-bit immediate value directly — reusing R0168's own already-verified
big-endian byte order, mirroring Absolute Long's own shape exactly
(though there the 32-bit value read was an ADDRESS to dereference;
here it directly IS the value).

## THIS MECHANISM HAS NO WRITE DIRECTION, BY CONSTRUCTION - for a
GENUINELY DIFFERENT REASON than either PC-relative mechanism

Re-verified fresh (not assumed) via direct inspection of ADD's own
R0085 finding and Musashi's own opcode table: an immediate value has
no address at all to write back to — the concept of "AND.L Dn,#imm"
is not merely forbidden by hardware convention (the way PC-relative
destinations are), it is not even semantically well-formed (there is
nothing to be an lvalue). Confirmed via Musashi's own opcode table:
across every AND destination row, the destination spec-ea column
NEVER contains `i` — immediate is exclusively a source-side concept.

## PC advancement

`pc += 6` (opcode word + two 16-bit immediate extension words),
identical to Absolute Long's own R0168 advancement amount, for an
unrelated reason (there the two words formed an address; here they
form the value itself).

## A7 aliasing: NOT APPLICABLE, for a genuinely THIRD distinct reason
in AND's own history

After Absolute's "no register operand of any kind" and PC-relative's
"base is the program counter": there is no register operand of ANY
role whatsoever, not even an index — the extension words themselves
ARE the value.

## ONE fallible Memory operation only

The 32-bit immediate read — no "effective address read failure" test
category applies here, a genuinely new test-suite shape distinct from
every prior AND addressing mode's own two-plus-fallible-operation
shape.

## No adjacency hazard, and AND's own FIRST TEN-sibling non-collision
proof

Re-confirmed against AND's own plain-indirect (R0144), displacement
(R0156), indexed (R0160), absolute short (R0164), absolute long
(R0168), PC-relative displacement (R0172), PC-relative indexed
(R0173), `Dn,Dn` (R0016) rows, and MULU.W's own opmode-011 shape —
the final and largest non-collision proof AND's own addressing-mode
surface will ever require.

## CCR

Identical formula to R0144's own finding.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the thirty-second
consecutive Release in AND's own fresh sub-streak (52nd overall since
R0123's own ADR-0008), despite the genuinely new single-fallible-
operation handler shape. ADR-0005 is unaffected — `am_memory_read32`
is reused entirely unchanged. ADR-0007 is unaffected — one more row,
decoded exactly like every other row. WITH THIS RELEASE, AND's own
addressing-mode coverage is complete at `.L` size for ALL TEN
mechanisms — only the byte/word Immediate wave remains before AND's
own addressing-mode surface is 100% closed.

## What remains deferred

`AND.B/W #imm,Dn` (byte/word wave, closes AND's own entire
addressing-mode surface); OR/EOR's own `<ea>` support; every other
non-MOVE/non-ADD/non-SUB/non-CMP instruction family's own
addressing-mode support; JMP, JSR.
