# Technical Specification — ADD.L (An)+,Dn Semantics
Release: R0063_CPU_Add_Postincrement

## Objective
Derive `ADD.L (An)+,Dn`'s encoding as the SECOND ADD addressing-mode
mechanism — Postincrement — mirroring MOVE's own R0029 establishment
pattern, now that ADD's own plain Address Register Indirect matrix is
fully complete (R0059-R0062).

## Encoding

```
ADD.L (An)+,Dn: 1101 DDD 010 011 AAA
```
No extension word.

## Same MASK shape, effective-address MODE field changes from `010`
to `011`

`AM_CPU_OPCODE_ADD_L_PI_DN_MASK = 0xF1F8` — identical shape to every
ADD row so far. `AM_CPU_OPCODE_ADD_L_PI_DN_MATCH = 0xD098` (from
`0xD090`, changing bits 5-3: `010` -> `011`, the identical `+0x08`
step MOVE's own R0029 already used deriving `0x2018` from `0x2010`).
Verified via direct bit construction and cross-checked against
Musashi's own opcode-table row (the general `add 32 er .` catch-all,
allowed-ea legend `A+-DXWLdxI` — the `+` letter confirms
postincrement as a legal source class, no dedicated named row
needed).

## The address-computation mechanics: MOVE's own R0029 machinery,
reused byte-for-byte unchanged

`read_address_register`/`write_address_register` (R0025/R0029) are
called exactly as R0029's own `handle_move_l_pi_dn` calls them: the
value is read from the CURRENT address, and only on a successful read
is the address register incremented by 4. This ordering was
explicitly re-verified (not assumed) via a dedicated test
(`test_add_l_pi_dn_reads_before_incrementing`) that plants DIFFERENT
values at the pre- and post-increment addresses and confirms the
pre-increment value is the one fetched.

`write_address_register` is reused at a genuinely new (ADD's own)
call site — confirming this helper's own design is truly mnemonic-
agnostic, the same confirmation `read_address_register` already
received at R0059.

## CCR

Identical formula to R0059's own plain-indirect finding — re-
confirmed, not assumed, that fetching from the pre-increment address
changes nothing about how the fetched value composes with ADD's own
V/C/X computation.

## A7 byte-size exception: not yet relevant

MOVE's own R0031 finding (A7 advances by 2, not 1, for a byte-sized
postincrement) only applies to a byte-sized wave — deferred explicitly
to ADD's own eventual byte/word postincrement Release, to be
re-confirmed there rather than assumed.

## PC advancement

`pc += 2` (opcode word only) — postincrement has no extension word
either.

## One fallible Memory operation

The source read; if it fails, the address register is NOT
incremented — identical to MOVE's own R0029 finding, confirmed via a
dedicated failure test.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/Dn,Dn rows (different ea-mode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 58th consecutive
Release.

## What remains deferred

`ADD.L Dn,(An)+` (write direction); `ADD.B/W (An)+,Dn`/`Dn,(An)+`
(byte/word waves, including the A7 byte-size exception re-
confirmation); every other addressing mode for ADD; SUB/CMP/AND/OR/
EOR's own `<ea>` support; every other non-MOVE instruction family's
own addressing-mode support; JMP, JSR.
