# Technical Specification — OR.B/W Dn,(An) Semantics
Release: R0180_CPU_Or_Address_Register_Indirect_Write_Byte_Word

## Objective
Derive Address Register Indirect's own byte/word wave, WRITE
direction, mirroring AND's own R0147 establishment pattern. Completes
Address Register Indirect at every size and direction — the FIRST of
OR's own ten mechanisms fully done.

## Encoding

```
OR.B Dn,(An): 1000 SSS 100 010 DDD
OR.W Dn,(An): 1000 SSS 101 010 DDD
```

## MATCH derivation

From OR.L Dn,(An)'s own R0178 `MATCH = 0x8190`, byte is opmode `100`
(`MATCH = 0x8110`, step `-0x80`) and word is opmode `101` (`MATCH =
0x8150`, step `-0x40`) — cross-checked against AND's own actual
`AM_CPU_OPCODE_AND_B_DN_AI_MATCH = 0xC110` /
`AM_CPU_OPCODE_AND_W_DN_AI_MATCH = 0xC150`, the identical
opmode-substitution step at the AND mnemonic boundary.

## Read-modify-write, narrowed: reused directly from R0178's own
finding

`am_memory_read8`/`read16` then `am_memory_write8`/`write16` at the
same address — the narrow write functions naturally touch only their
own width, so no manual "preserve the untouched bytes" logic is
needed (confirmed by direct inspection of AND's own
`handle_and_b_dn_ai`). A dedicated adjacent-bytes non-clobbering test
proves this directly: distinctive poison values placed immediately
before and after the target address both survive untouched.

## Fallible-operation count

TWO per size (destination read, destination write; no extension
word), same shared-bounds-check behavior as R0178's own `.L`-size
finding.

## CCR

R0178's own formula reused unchanged.

## A7 aliasing

NOT APPLICABLE at Address Register Indirect (no auto-modify), but
APPLICABLE at the destination role, confirmed at each size (byte
tests usp/user-mode, word tests ssp/supervisor-mode, splitting
coverage rather than duplicating both cases at both sizes, matching
AND's own R0147 convention).

## PC advancement

`pc += 2` at both sizes.

## No adjacency hazard

Confirmed against `OR.B/W (An),Dn` (R0179, opmode `000`/`001`), `OR.L
Dn,(An)` (R0178, opmode `100`), and `OR.B/W Dn,Dn` (R0019, mode
`000`).

## No new ADR

Reasoned fresh against Manifest Sec 7.5. ADR-0005 is unaffected — the
same `am_memory_read8`/`read16`/`write8`/`write16` primitives, reused
unchanged from R0178's own write-direction Address Register Indirect
finding, narrowed exactly as R0179's own byte/word read wave.
ADR-0007 is unaffected — two more rows, decoded exactly like every
other row.

## MAJOR MILESTONE THIS RELEASE ESTABLISHES

OR's own Address Register Indirect mechanism reaches 100% completion
at every size and direction — the FIRST of OR's own ten
addressing-mode mechanisms fully done.

## What remains deferred

Every other OR addressing-mode mechanism (Postincrement,
Predecrement, Displacement, Indexed, Absolute Short, Absolute Long,
PC-relative Displacement, PC-relative Indexed, Immediate); EOR's own
`<ea>` support; every other non-MOVE/non-ADD/non-SUB/non-CMP/non-AND
instruction family's own addressing-mode support; JMP, JSR.
