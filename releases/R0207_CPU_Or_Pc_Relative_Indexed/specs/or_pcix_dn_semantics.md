# Technical Specification — OR.L (d8,PC,Xn),Dn Semantics
Release: R0207_CPU_Or_Pc_Relative_Indexed

## Objective
Derive `OR.L (d8,PC,Xn),Dn`'s encoding as the NINTH OR
addressing-mode mechanism — Program Counter Indirect with Index (8-Bit
Displacement) — mirroring MOVE's own R0055/ADD's own R0083/AND's own
R0173 establishment pattern, deliberately scoped to `.L` size, read
direction only (the ONLY direction this mechanism will ever have).

## Encoding

```
OR.L (d8,PC,Xn),Dn: 1000 DDD 010 111 011
                     <index/W-L/displacement extension word>
```

## Same MASK shape as R0205, sub-mode increment continues

`AM_CPU_OPCODE_OR_L_PCIX_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_OR_L_PCIX_DN_MATCH = 0x80BB` (from
R0205's own `0x80BA`, continuing the sub-mode-increments-by-1
arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
boundaries). Verified via direct bit construction and cross-checked
against AND's own actual `AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH = 0xC0BB`.

## The base value: reused directly from R0205's own finding

The base is `cpu->pc + 2`, IDENTICAL to R0205's own PC-relative
Displacement base. Reused unchanged here rather than re-derived, since
this is a property of PC-relative addressing in general, not specific
to Displacement vs. Indexed.

## The index decode: reused directly from R0193's own Indexed formula

Confirmed at MOVE's own R0055/ADD's own R0083/AND's own R0173 to be
decoded IDENTICALLY regardless of what the base itself is (the brief
extension word's own sub-fields — index register type, number, W/L
size bit, and signed 8-bit displacement — never depend on the base
parameter): effective address = `(cpu->pc + 2) + Xn(sign-extended per
its own W/L bit) + sign-extend(8-bit displacement)` — R0193's own
three-term sum, reapplied unchanged, with `cpu->pc + 2` substituted
for `read_address_register(cpu, reg_an)` as the BASE.
`read_address_register` is NOT called for the base (the base is the
program counter), but IS still called for the INDEX role, exactly as
R0193's own handler already does — the first OR mechanism to combine
"no register base" with "a real register index" in one handler.

## THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION

Re-verified fresh (not assumed) via direct inspection of AND's own
R0173 finding and Musashi's own opcode table (no `or ... pcix x`-
shaped destination row exists anywhere): the Motorola PRM does not
permit PC-relative addressing modes as a destination `<ea>` for ANY
instruction. This mechanism shares R0205's own just-confirmed finding
for PC-relative Displacement, re-verified independently rather than
assumed to transfer merely because Displacement already confirmed it
for OR.

## Two sequential fallible Memory reads

Extension word (at `pc+2`), then effective address, reapplying R0193's
own/R0205's own two-step-fallible-read discipline unchanged.

## CCR

Identical formula to R0177's own plain-indirect finding.

## A7 aliasing: NOT APPLICABLE to the BASE, APPLICABLE to the INDEX

There is no base register at all (same reason as R0205), but the INDEX
register role — reused from R0193 — CAN be A7, exactly as R0193's own
dedicated A7-as-index tests already establish; this transfers
unchanged because the index decode itself is unchanged.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word), identical to
R0193's own Indexed `.L` form and R0205's own PC-relative Displacement
`.L` form.

## No adjacency hazard: OR's own eight-sibling non-collision proof

Confirmed against OR's own plain-indirect (R0177), displacement
(R0189), indexed (R0193), absolute short (R0197), absolute long
(R0201), PC-relative displacement (R0205), `Dn,Dn` (R0016) rows, and
DIVU.W's own opmode-011 shape — eight distinct sibling shapes in
total, none of which collide with this Release's own new
ea-mode-111/sub-mode-011 row.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005/ADR-0007 unaffected
— combining R0193's own index-decode machinery with R0205's own
program-counter-as-base machinery is a data-flow-level composition of
two ALREADY-PROVEN mechanisms, not a new subsystem relationship or
dispatch shape.

## Test-authoring hazard avoided from the outset

`CPU_MILESTONE_STATE.md`'s own Gate 0 research flagged AND's own R0173
test-authoring bug in advance (a destination write colliding with and
corrupting the extension word at the same address if the effective
address is not deliberately offset clear of it). This Release applied
the fix (nonzero displacement placing the effective address away from
the extension word) proactively in every test from the outset — zero
test-authoring bugs resulted.

## What remains deferred

`OR.L Dn,(d8,PC,Xn)` — permanently out of scope. `OR.B/W
(d8,PC,Xn),Dn` (byte/word waves); Immediate addressing; EOR's own
`<ea>` support; every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support; JMP, JSR.
