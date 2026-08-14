# Technical Specification — ADD.L (d8,PC,Xn),Dn Semantics
Release: R0083_CPU_Add_PC_Relative_Indexed

## Objective
Derive `ADD.L (d8,PC,Xn),Dn`'s encoding as the NINTH ADD addressing-
mode mechanism — Program Counter Indirect with Index — mirroring
MOVE's own R0055 establishment pattern, deliberately scoped to `.L`
size, read direction only (the ONLY direction this mechanism will ever
have).

## Encoding

```
ADD.L (d8,PC,Xn),Dn: 1101 DDD 010 111 011
                       <16-bit brief extension word>
```

## Same MASK shape as R0081, sub-mode increment continues

`AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK = 0xF1FF` (identical to every prior
mode-111 mask). `AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH = 0xD0BB` (from
R0081's own `0xD0BA`, continuing the sub-mode-increments-by-1
arithmetic already confirmed across four successive steps at both the
MOVE (`0x2038`→`0x2039`→`0x203A`→`0x203B`) and ADD
(`0xD0B8`→`0xD0B9`→`0xD0BA`) mnemonic boundaries). Verified via direct
bit construction and cross-checked against the cached Musashi
opcode-table source (the general `add 32 er .` catch-all row,
allowed-ea legend `A+-DXWLdxI` — the lowercase `x` letter confirms
PC-relative indexed as a legal source class).

## Base value: reused directly from MOVE's own R0055 finding

The base is `cpu->pc + 2`, IDENTICAL to R0081's own PC-relative
Displacement base. This was already independently re-verified at
MOVE's own R0055 against a SECOND, separate Musashi function
(`m68ki_get_ea_pcix`, which delegates to the same `m68ki_get_ea_ix`
function R0041's own Indexed handler is grounded in, passing `REG_PC`
as the base parameter by value before its own extension-word read
advances it) — confirming the identical base-capture pattern R0053
first found, from two separate functions rather than assumed to
transfer merely because both are "PC-relative." Reused unchanged here
rather than re-derived, since this is a property of PC-relative
addressing in general.

## Index decode: reused directly from R0072's own Indexed formula

The brief extension word's own sub-fields — index register type via
bit 15, index register number via bits 14-12, W/L size via bit 11, and
a signed 8-bit displacement via bits 7-0 — are decoded IDENTICALLY
regardless of what the base itself is (confirmed at MOVE's own R0055
by direct inspection of `m68ki_get_ea_ix`'s own body, which never lets
the base parameter influence the extension word's own bit-field
layout). R0072's own decode logic is therefore reused verbatim.

## Effective address

`(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
sign-extend(8-bit displacement)` — R0072's own three-term sum,
reapplied unchanged, with `cpu->pc + 2` substituted for
`read_address_register(cpu, reg_an)` as the BASE only.
`read_address_register` is NOT called for the base (the base is the
program counter), but IS still called for the INDEX role, exactly as
R0072's own handler already does — the FIRST ADD mechanism to combine
"no register base" with "a real register index" in one handler.

## THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
CONSTRUCTION

Reused directly from MOVE's own R0055 finding (itself confirmed fresh
there, not assumed to transfer from R0053's own `pcdi` finding, by
checking Musashi's own opcode table for the absence of any
`pcix`-destination row). This is the SECOND ADD addressing-mode
mechanism to permanently break the "read Release later mirrored by
write Release" pattern, after PC-relative Displacement (R0081).

## Two sequential fallible Memory reads

Extension word (at `pc+2`), then effective address, reapplying
R0072's/R0081's own two-step-fallible-read discipline unchanged.

## CCR

Identical formula to R0059's own plain-indirect finding.

## A7 aliasing: NOT APPLICABLE to the BASE, but the INDEX role CAN be
A7

There is no base register at all (same reason as R0081), but the
INDEX register role — reused from R0072 — CAN be A7, exactly as
R0072's own dedicated A7-as-index tests already establish; this
transfers unchanged because the index decode itself is unchanged.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word), identical
to R0072's own Indexed `.L` form and R0081's own PC-relative
Displacement `.L` form.

## No adjacency hazard: ADD's own FIRST NINE-sibling non-collision
proof

Re-confirmed against ADDA (different opmode) and ADD's own
plain-indirect (R0059), postincrement (R0063), predecrement (R0066),
displacement (R0069), indexed (R0072), absolute short (R0075),
absolute long (R0078), PC-relative displacement (R0081), and `Dn,Dn`
(R0010) rows — nine distinct sibling shapes in total.

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 82nd consecutive
Release. ADR-0005 is unaffected — the same `am_memory_read16`/
`read32` primitives. ADR-0007 is unaffected — one more row, decoded
exactly like every other row; combining R0072's own index-decode
machinery with R0081's own program-counter-as-base machinery is a
data-flow-level composition of two ALREADY-PROVEN mechanisms, not a
new subsystem relationship or dispatch shape.

## What remains deferred

`ADD.L Dn,(d8,PC,Xn)` — permanently out of scope. `ADD.B/W
(d8,PC,Xn),Dn` (byte/word waves); Immediate addressing (the final
remaining ADD addressing-mode sub-form); every other addressing mode
for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support; every other non-MOVE
instruction family's own addressing-mode support; JMP, JSR.
