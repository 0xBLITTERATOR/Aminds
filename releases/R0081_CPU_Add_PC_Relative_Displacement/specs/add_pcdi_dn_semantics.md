# Technical Specification — ADD.L (d16,PC),Dn Semantics
Release: R0081_CPU_Add_PC_Relative_Displacement

## Objective
Derive `ADD.L (d16,PC),Dn`'s encoding as the EIGHTH ADD addressing-mode
mechanism — Program Counter Indirect with Displacement — mirroring
MOVE's own R0053 establishment pattern, deliberately scoped to `.L`
size, read direction only (the ONLY direction this mechanism will ever
have).

## Encoding

```
ADD.L (d16,PC),Dn: 1101 DDD 010 111 010
                    <16-bit signed displacement extension word>
```

## Same MASK shape as R0075/R0078, sub-mode increment continues

`AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH = 0xD0BA` (from
R0078's own `0xD0B9`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at both the MOVE (`0x2038`→`0x2039`→
`0x203A`) and ADD (`0xD0B8`→`0xD0B9`) mnemonic boundaries). Verified
via direct bit construction and cross-checked against the cached
Musashi opcode-table source (the general `add 32 er .` catch-all row,
allowed-ea legend `A+-DXWLdxI` — the lowercase `d` letter confirms
PC-relative displacement as a legal source class).

## Effective address: reused directly from MOVE's own R0053 finding

`(cpu->pc + 2) + sign_extend(displacement)` — the base is the address
OF THE EXTENSION WORD ITSELF, not the opcode word's own address and
not the address following the extension word. This fact was originally
verified against Musashi's own `m68ki_get_ea_pcdi` C implementation at
MOVE's own R0053, and is reused unchanged here since it is a property
of PC-relative addressing in general, not specific to any one
mnemonic. No `read_address_register` call at all — the base is the
program counter, not any entry in `cpu->d[]`/`cpu->a[]`, a genuinely
NEW register role for ADD (every prior ADD mechanism's own base, when
it had one, came from the A0-A7 file).

## THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION

Reused directly from MOVE's own R0053 finding: the Motorola PRM does
not permit PC-relative addressing modes as a destination `<ea>` for
ANY instruction, and Musashi's own opcode table confirms this by
omission — no `add ... pcdi d`-shaped destination row exists anywhere.
Every ADD addressing-mode mechanism so far (R0059-R0080) established a
read-direction Release later mirrored by a write-direction Release —
this mechanism explicitly BREAKS that pattern, permanently, not merely
"not yet implemented."

## Two sequential fallible Memory reads

Extension word (at `pc+2`), then effective address, reapplying R0069's
own two-step-fallible-read discipline unchanged. On EITHER failure,
`cpu` is left completely unmodified and `pc` is NOT advanced.

## CCR

Identical formula to R0059's own plain-indirect finding — re-confirmed
via a full four-quadrant boundary matrix.

## A7 aliasing: NOT APPLICABLE, a FOURTH distinct reason

Different from Absolute Short/Long's own "no register operand
whatsoever" reason (itself already a third distinct reason after
displacement/indexed's "no auto-modify"): here, PC-relative addressing
has no An/Dn register operand of any kind — the base is the program
counter itself, architecturally separate from the A0-A7 file entirely.

## PC advancement

`pc += 4` (opcode word + one 16-bit displacement extension word),
identical to Displacement addressing's own `.L` form (R0069).

## No adjacency hazard: the project's own ADD-side first eight-sibling
non-collision proof

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect (R0059), postincrement (R0063), predecrement (R0066),
displacement (R0069), indexed (R0072), absolute short (R0075),
absolute long (R0078), and `Dn,Dn` (R0010) rows — eight distinct
sibling shapes in total, none of which collide with this Release's own
new ea-mode-111/sub-mode-010 row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 80th consecutive
Release. ADR-0005 is unaffected — the same `am_memory_read16`/`read32`
primitives. ADR-0007 is unaffected — one more row, decoded exactly
like every other row; using `cpu->pc` itself as an address-computation
input is instruction semantics, not a new CPU-Memory interaction
shape — `cpu->pc` was already being read by every prior handler for
its own extension-word fetch, just never before used as an ARITHMETIC
BASE.

## What remains deferred

`ADD.L Dn,(d16,PC)` — permanently out of scope. `ADD.B/W (d16,PC),Dn`
(byte/word waves); `ADD.L (d8,PC,Xn),Dn` (PC-relative Indexed);
Immediate addressing; every other addressing mode for ADD; SUB/CMP/
AND/OR/EOR's own `<ea>` support; every other non-MOVE instruction
family's own addressing-mode support; JMP, JSR.
