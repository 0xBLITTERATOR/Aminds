# Technical Specification — AND.L (d16,PC),Dn Semantics
Release: R0172_CPU_And_Pc_Relative_Displacement

## Objective
Derive `AND.L (d16,PC),Dn`'s encoding as the EIGHTH AND addressing-mode
mechanism — Program Counter Indirect with Displacement — mirroring
MOVE's own R0053/ADD's own R0081 establishment pattern, deliberately
scoped to `.L` size, read direction only (the ONLY direction this
mechanism will ever have).

## Encoding

```
AND.L (d16,PC),Dn: 1100 DDD 010 111 010
                    <16-bit signed displacement extension word>
```

## Same MASK shape as R0164/R0168, sub-mode increment continues

`AM_CPU_OPCODE_AND_L_PCDI_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH = 0xC0BA` (from
R0168's own `0xC0B9`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, and AND mnemonic
boundaries). Verified via direct bit construction and cross-checked
against the cached Musashi opcode-table source (the general
`and 32 er .` catch-all row, allowed-ea legend including a lowercase
`d` — confirming PC-relative displacement as a legal source class).

## Effective address: reused directly from MOVE's own R0053/ADD's own
R0081 finding

`(cpu->pc + 2) + sign_extend(displacement)` — the base is the address
OF THE EXTENSION WORD ITSELF, not the opcode word's own address and not
the address following the extension word. This fact was originally
verified against Musashi's own `m68ki_get_ea_pcdi` C implementation at
MOVE's own R0053, and is reused unchanged here since it is a property
of PC-relative addressing in general, not specific to any one mnemonic.
No `read_address_register` call at all — the base is the program
counter, not any entry in `cpu->d[]`/`cpu->a[]`, a genuinely NEW
register role for AND (every prior AND mechanism's own base, when it
had one, came from the A0-A7 file).

## THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION

Re-verified fresh (not assumed) via direct inspection of ADD's own
R0081 finding and its own citation of Musashi's own opcode table: the
Motorola PRM does not permit PC-relative addressing modes as a
destination `<ea>` for ANY instruction, and Musashi's own opcode table
confirms this by omission — no `and ... pcdi d`-shaped destination row
exists anywhere. Every AND addressing-mode mechanism so far
(R0144-R0171) established a read-direction Release later mirrored by a
write-direction Release — this mechanism explicitly BREAKS that
pattern, permanently, not merely "not yet implemented."

## Two sequential fallible Memory reads

Extension word (at `pc+2`), then effective address, reapplying R0156's
own two-step-fallible-read discipline unchanged. On EITHER failure,
`cpu` is left completely unmodified and `pc` is NOT advanced.

## CCR

Identical formula to R0144's own plain-indirect finding (N/Z
data-dependent, V/C unconditionally cleared, X never touched) —
re-confirmed via dedicated tests.

## A7 aliasing: NOT APPLICABLE, a THIRD distinct reason

Different from Absolute Short/Long's own "no register operand
whatsoever" reason: here, PC-relative addressing has no An/Dn register
operand of any kind — the base is the program counter itself,
architecturally separate from the A0-A7 file entirely.

## PC advancement

`pc += 4` (opcode word + one 16-bit displacement extension word).

## No adjacency hazard: AND's own five-sibling non-collision proof

Confirmed against AND's own plain-indirect (R0144), displacement
(R0156), absolute short (R0164), absolute long (R0168), `Dn,Dn`
(R0016) rows, and MULU.W's own opmode-011 shape — five distinct
sibling shapes in total, none of which collide with this Release's own
new ea-mode-111/sub-mode-010 row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the twenty-ninth consecutive
Release in AND's own fresh sub-streak (49th overall since R0123's own
ADR-0008). ADR-0005 is unaffected — the same `am_memory_read16`/
`read32` primitives. ADR-0007 is unaffected — one more row, decoded
exactly like every other row; using `cpu->pc` itself as an
address-computation input is instruction semantics, not a new
CPU-Memory interaction shape — `cpu->pc` was already being read by
every prior handler for its own extension-word fetch, just never
before used as an ARITHMETIC BASE for AND specifically (already
established for ADD at R0081).

## What remains deferred

`AND.L Dn,(d16,PC)` — permanently out of scope. `AND.B/W (d16,PC),Dn`
(byte/word waves); `AND.L (d8,PC,Xn),Dn` (PC-relative Indexed);
Immediate addressing; every other addressing mode for AND; OR/EOR's
own `<ea>` support; every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support; JMP, JSR.
