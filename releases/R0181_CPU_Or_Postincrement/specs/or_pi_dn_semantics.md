# Technical Specification — OR.L (An)+,Dn Semantics
Release: R0181_CPU_Or_Postincrement

## Objective
Derive `OR.L (An)+,Dn`'s encoding as OR's own SECOND addressing-mode
mechanism — Postincrement, READ direction — mirroring AND's own R0148
establishment pattern for this same mechanism.

## Encoding

```
OR.L (An)+,Dn: 1000 DDD 010 011 SSS
```

## MATCH derivation

From OR.L (An),Dn's own R0177 `MATCH = 0x8090`, Postincrement is
ea-mode `011` (`+0x08` step from Address Register Indirect's own
`010`). `MATCH = 0x8098`, cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_L_PI_DN_MATCH = 0xC098` (from its own `0xC090`, the
identical step).

## Read-then-increment ordering: reused directly from AND's own R0148
finding

Confirmed by direct inspection of AND's own `handle_and_l_pi_dn`: the
source is read at the PRE-increment address FIRST; only on a
successful read is the address register incremented by 4 (the `.L`
operand's own width). A failed read leaves the address register
completely untouched.

## Fallible-operation count

ONE Memory operation (no extension word at this mechanism).

## CCR

OR.L (An),Dn's own R0177 formula reused unchanged.

## A7 aliasing

NOT APPLICABLE for the stack-alignment increment exception at `.L`
size (the `+2`/`-2` A7 exception only matters for byte-size
Postincrement/Predecrement) — A7 register aliasing itself is still
fully applicable and tested in both privilege modes, confirming the
full `+4` increment.

## PC advancement

`pc += 2` (no extension word).

## No adjacency hazard

Confirmed against `OR.L (An),Dn` (R0177, ea-mode `010`), `OR.L Dn,Dn`
(R0016, mode `000`), and DIVU.W's own opmode-011 shape — the field
being tested is the OPMODE, a different 3-bit field from the EA-MODE
this Release's own new row occupies.

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read32`/`read_address_register`/
`write_address_register` primitives, reused unchanged from AND's own
R0148 Postincrement finding. ADR-0007 is unaffected — one more row,
decoded exactly like every other row.

## What remains deferred

`OR.L Dn,(An)+` (write-direction mirror); `OR.B/W (An)+,Dn` (byte/word
wave); every other OR addressing-mode mechanism; EOR's own `<ea>`
support; every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support; JMP, JSR.
