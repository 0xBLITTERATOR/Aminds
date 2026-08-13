# Technical Specification — ADD.L Dn,-(An) Semantics
Release: R0067_CPU_Add_Predecrement_Write

## Objective
Derive `ADD.L Dn,-(An)`'s encoding as R0066's own write-direction
mirror. Like R0060's/R0064's own findings, this is NOT a plain write —
it is a read-modify-write PLUS a decrement-before-access side effect.

## Encoding

```
ADD.L Dn,-(An): 1101 DDD 110 100 AAA
```
No extension word.

## Same MASK shape, combining R0060's own opmode with R0066's own
ea-mode

`AM_CPU_OPCODE_ADD_L_DN_PD_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_DN_PD_MATCH
= 0xD1A0` (opmode `110`, long `Dn,<ea>`, same as R0060/R0064; ea-mode
`100`, predecrement, the identical `+0x10` step R0066 already used
deriving `0xD0A0` from `0xD090`). Verified via direct bit construction
and cross-checked against the cached Musashi opcode-table row (the
general `add 32 re .` catch-all, allowed-ea legend `A+-DXWL...` — the
`-` letter confirms predecrement as a legal destination class too).

## Ordering: decrement-before-access, combined with read-modify-write

The new (decremented) address is computed FIRST — subtracting 4 from
An's own current value — and BOTH the internal read and the final
write happen AT that new address. The decremented address is held in
a local variable and only committed via `write_address_register`
AFTER the WRITE (the last of two Memory operations) succeeds — the
same "cpu completely untouched on any failure" invariant every prior
auto-modify write handler follows (R0030/R0032/R0034/R0064).

## Three distinct outcomes, each with its own dedicated test

(a) the destination READ (at the new address) fails — `cpu` and the
address register both untouched; (b) in this project's own flat
Memory model, a genuinely separate "read succeeds, write fails"
scenario does not exist (read and write share one bounds check at one
address) — documented explicitly via a dedicated test that confirms
the success path instead, mirroring R0060's/R0064's own equivalent
finding; (c) success — `Dn` unchanged (pure source), Memory holds the
sum at the new address, the address register is decremented by 4.

## CCR

Identical formula to R0060's own finding, unaffected by the decrement
— re-confirmed via a full four-quadrant boundary matrix.

## PC advancement

`pc += 2` (opcode word only) — predecrement has no extension word
either.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/predecrement-read/Dn,Dn rows (different
ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 63rd consecutive
Release. `write_address_register` (R0029/R0066) is reused unchanged,
now combined with a read-modify-write AND a decrement-before-access
ordering for the first time — a data-flow-level composition of two
already-proven mechanisms (R0060's own read-modify-write shape,
R0066's own decrement-before-access ordering), not a new subsystem
relationship or dispatch shape.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Predecrement mechanism is fully complete
at `.L` size, both directions — the THIRD ADD addressing-mode
mechanism to reach full completion.

## What remains deferred

`ADD.B/W -(An),Dn`/`Dn,-(An)` (byte/word waves, including the A7
PREdecrement exception, not yet re-confirmed for ADD); every other
addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support;
every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR.
