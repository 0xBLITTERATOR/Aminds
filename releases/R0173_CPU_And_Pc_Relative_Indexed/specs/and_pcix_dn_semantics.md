# Technical Specification — AND.L (d8,PC,Xn),Dn Semantics
Release: R0173_CPU_And_Pc_Relative_Indexed

## Objective
Derive `AND.L (d8,PC,Xn),Dn`'s encoding as the NINTH AND
addressing-mode mechanism — Program Counter Indirect with Index (8-Bit
Displacement) — mirroring MOVE's own R0055/ADD's own R0083
establishment pattern, deliberately scoped to `.L` size, read direction
only (the ONLY direction this mechanism will ever have).

## Encoding

```
AND.L (d8,PC,Xn),Dn: 1100 DDD 010 111 011
                      <index/W-L/displacement extension word>
```

## Same MASK shape as R0172, sub-mode increment continues

`AM_CPU_OPCODE_AND_L_PCIX_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH = 0xC0BB` (from
R0172's own `0xC0BA`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, and AND mnemonic
boundaries). Verified via direct bit construction and cross-checked
against the cached Musashi opcode-table source (the general
`and 32 er .` catch-all row, allowed-ea legend including a lowercase
`x` — confirming PC-relative indexed as a legal source class).

## The base value: reused directly from R0172's own finding

The base is `cpu->pc + 2`, IDENTICAL to R0172's own PC-relative
Displacement base. Reused unchanged here rather than re-derived, since
this is a property of PC-relative addressing in general, not specific
to Displacement vs. Indexed.

## The index decode: reused directly from R0160's own Indexed formula

Confirmed at MOVE's own R0055/ADD's own R0083 to be decoded
IDENTICALLY regardless of what the base itself is (the brief extension
word's own sub-fields — index register type, number, W/L size bit, and
signed 8-bit displacement — never depend on the base parameter):
effective address = `(cpu->pc + 2) + Xn(sign-extended per its own W/L
bit) + sign-extend(8-bit displacement)` — R0160's own three-term sum,
reapplied unchanged, with `cpu->pc + 2` substituted for
`read_address_register(cpu, reg_an)` as the BASE. `read_address_register`
is NOT called for the base (the base is the program counter), but IS
still called for the INDEX role, exactly as R0160's own handler already
does — the first AND mechanism to combine "no register base" with "a
real register index" in one handler.

## THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION

Re-verified fresh (not assumed) via direct inspection of ADD's own
R0083 finding and Musashi's own opcode table (no `and ... pcix x`-
shaped destination row exists anywhere): the Motorola PRM does not
permit PC-relative addressing modes as a destination `<ea>` for ANY
instruction. This mechanism shares R0172's own just-confirmed finding
for PC-relative Displacement, re-verified independently rather than
assumed to transfer merely because Displacement already confirmed it
for AND.

## Two sequential fallible Memory reads

Extension word (at `pc+2`), then effective address, reapplying R0160's
own/R0172's own two-step-fallible-read discipline unchanged.

## CCR

Identical formula to R0144's own plain-indirect finding.

## A7 aliasing: NOT APPLICABLE to the BASE, APPLICABLE to the INDEX

There is no base register at all (same reason as R0172), but the INDEX
register role — reused from R0160 — CAN be A7, exactly as R0160's own
dedicated A7-as-index tests already establish; this transfers
unchanged because the index decode itself is unchanged.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word), identical to
R0160's own Indexed `.L` form and R0172's own PC-relative Displacement
`.L` form.

## No adjacency hazard: AND's own eight-sibling non-collision proof

Confirmed against AND's own plain-indirect (R0144), displacement
(R0156), indexed (R0160), absolute short (R0164), absolute long
(R0168), PC-relative displacement (R0172), `Dn,Dn` (R0016) rows, and
MULU.W's own opmode-011 shape — eight distinct sibling shapes in
total, none of which collide with this Release's own new
ea-mode-111/sub-mode-011 row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the thirtieth consecutive
Release in AND's own fresh sub-streak (50th overall since R0123's own
ADR-0008). ADR-0005/ADR-0007 unaffected — combining R0160's own
index-decode machinery with R0172's own program-counter-as-base
machinery is a data-flow-level composition of two ALREADY-PROVEN
mechanisms, not a new subsystem relationship or dispatch shape.

## What remains deferred

`AND.L Dn,(d8,PC,Xn)` — permanently out of scope. `AND.B/W
(d8,PC,Xn),Dn` (byte/word waves); Immediate addressing; OR/EOR's own
`<ea>` support; every other non-MOVE/non-ADD/non-SUB/non-CMP
instruction family's own addressing-mode support; JMP, JSR.
