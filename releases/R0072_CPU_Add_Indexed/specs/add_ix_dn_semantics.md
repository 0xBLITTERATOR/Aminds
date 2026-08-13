# Technical Specification — ADD.L (d8,An,Xn),Dn Semantics
Release: R0072_CPU_Add_Indexed

## Objective
Derive `ADD.L (d8,An,Xn),Dn`'s encoding as the FIFTH ADD addressing-
mode mechanism — Indexed — mirroring MOVE's own R0041 establishment
pattern, deliberately scoped to `.L` size, read direction only.

## Encoding

```
ADD.L (d8,An,Xn),Dn: 1101 DDD 010 110 AAA
                      <16-bit brief extension word>
```

## Same MASK shape, ea-mode substitution

`AM_CPU_OPCODE_ADD_L_IX_DN_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH
= 0xD0B0` (from R0059's own `0xD090`, changing ea-mode bits 5-3 from
`010` to `110` — a `+0x20` step, since the ea-mode field's own raw
contribution is `mode_value * 8`: mode 6 minus mode 2 is 4, times 8 is
0x20). Verified via direct bit construction, and cross-checked against
the cached Musashi opcode-table row (the general `add 32 er .`
catch-all, allowed-ea legend `A+-DXWLdxI` — the `X` letter confirms
`(d8,An,Xn)` as a legal source class).

## The brief extension word format — reused unchanged from MOVE's own
R0041 finding, re-verified fresh

A genuinely DIFFERENT shape from Displacement's own simple 16-bit
signed field (R0069). The 16-bit extension word (fetched at `pc+2`,
same as Displacement) packs FOUR sub-fields, confirmed by direct
inspection of `handle_move_l_ix_dn` (R0041) before reuse, not assumed
to transfer merely because both are "extension-word mechanisms":

- bit 15 = index register type (0=Dn, 1=An)
- bits 14-12 = index register number
- bit 11 = index size (0=sign-extended word, 1=full long)
- bits 7-0 = an 8-bit signed displacement (bits 10-8 always zero on
  the plain MC68000, no scale factor)

The effective address is a THREE-TERM SUM:
`An + Xn(sign-extended per its own size bit) + sign-extend(8-bit displacement)`.

## `read_address_register` reused at a second, genuinely new role

`read_address_register` (R0025) is reused unchanged for BOTH the base
register AND (when the index type bit selects an address register)
the index register itself — confirming this helper is reusable even
when called twice in the same handler for two DIFFERENT register
roles, not just at a new addressing mode.

## Two fallible Memory operations

The extension-word read AND the effective-address read — identical
failure shape to R0069's own Displacement finding: on EITHER failure,
`cpu` is left completely unmodified and `pc` is NOT advanced.

## CCR

Identical formula to R0059's own plain-indirect finding.

## No A7 exception on the base register (no auto-modify at all, same
as Displacement). The index register CAN independently be A7

`read_address_register`'s own existing A7-aliasing (usp/ssp) applies
identically whether the register plays the base role or the index
role, re-confirmed via a dedicated test for each privilege mode.

## PC advancement

`pc += 4` (opcode word + one 16-bit brief extension word), identical
to Displacement's own finding.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement/displacement/Dn,Dn rows (different
ea-mode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 70th consecutive
Release. `read_address_register` (R0025) and MOVE's own R0041
brief-extension-word decode are reused unchanged — a data-flow-level
composition of already-proven pieces, not a new subsystem relationship
or dispatch shape.

## What remains deferred

`ADD.L Dn,(d8,An,Xn)` (the write-direction mirror, R0073+); ADD's own
byte/word indexed waves; every other addressing mode for ADD (absolute
short/long, PC-relative, immediate); SUB/CMP/AND/OR/EOR's own `<ea>`
support; every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR.
