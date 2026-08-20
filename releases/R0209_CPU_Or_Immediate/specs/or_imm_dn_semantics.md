# Technical Specification — OR.L #imm,Dn Semantics
Release: R0209_CPU_Or_Immediate

## Objective
Derive `OR.L #imm,Dn`'s encoding as the TENTH AND FINAL OR
addressing-mode mechanism — Immediate — mirroring MOVE's own R0057/
ADD's own R0085/AND's own R0175 establishment pattern, deliberately
scoped to `.L` size, read direction only (the ONLY direction this
mechanism will ever have).

## Encoding

```
OR.L #imm,Dn: 1000 DDD 010 111 100
               <32-bit immediate value, two 16-bit extension words>
```

## Same MASK shape as R0207, sub-mode increment continues

`AM_CPU_OPCODE_OR_L_IMM_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_OR_L_IMM_DN_MATCH = 0x80BC` (from
R0207's own `0x80BB`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
boundaries). Verified via direct bit construction and cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_L_IMM_DN_MATCH = 0xC0BC`.

## THE KEY FACT: no effective-address computation at all

Reused directly from MOVE's own R0057/ADD's own R0085/AND's own R0175
finding: immediate operands are NOT fetched via any effective-address
computation — the extension word(s) themselves ARE the operand's own
value. A single `am_memory_read32` call at `cpu->pc + 2` reads the
full 32-bit immediate value directly, reusing R0201's own
already-verified big-endian byte order. This is the FIRST OR
addressing-mode handler with only ONE fallible Memory operation total.

## THIS MECHANISM HAS NO WRITE DIRECTION, FOR A GENUINELY DIFFERENT
REASON THAN EITHER PC-RELATIVE MECHANISM

Re-verified fresh (not assumed) via direct inspection of AND's own
R0175 finding and Musashi's own opcode table: an immediate value has
no address at all to write back to — the concept of "OR.L Dn,#imm" is
not merely forbidden by hardware convention (the way PC-relative
destinations are), it is not even semantically well-formed (there is
nothing to be an lvalue).

## CCR

Identical formula to R0177's own plain-indirect finding.

## A7 aliasing: NOT APPLICABLE

No register operand of ANY role whatsoever, not even an index — a
genuinely simpler case than every prior OR mechanism.

## PC advancement

`pc += 6` (opcode word + two 16-bit immediate extension words).

## No adjacency hazard: OR's own ten-sibling non-collision proof

Confirmed against OR's own plain-indirect (R0177), displacement
(R0189), indexed (R0193), absolute short (R0197), absolute long
(R0201), PC-relative displacement (R0205), PC-relative indexed
(R0207), `Dn,Dn` (R0016) rows, and DIVU.W's own opmode-011 shape —
NINE distinct sibling shapes plus the opmode-011 regression, the
final and largest non-collision proof OR's own addressing-mode
surface will ever require.

## No new ADR

Reasoned fresh against Manifest Sec 7.5, despite the genuinely new
single-fallible-operation handler shape. ADR-0005/ADR-0007 unaffected
— one more row, a single `am_memory_read32` call, no new CPU-Memory
interaction shape.

## What remains deferred

`OR.L Dn,#imm` — permanently out of scope. `OR.B/W #imm,Dn`
(byte/word wave). EOR's own `<ea>` support. Every other
non-MOVE/non-ADD/non-SUB/non-CMP/non-AND instruction family's own
addressing-mode support. JMP, JSR.
