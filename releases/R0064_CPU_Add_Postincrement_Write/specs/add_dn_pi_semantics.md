# Technical Specification — ADD.L Dn,(An)+ Semantics
Release: R0064_CPU_Add_Postincrement_Write

## Objective
Derive `ADD.L Dn,(An)+`'s encoding as R0063's own write-direction
mirror. Like R0060's own plain-indirect finding, this is NOT a plain
write — it is a read-modify-write PLUS a postincrement side effect.

## Encoding

```
ADD.L Dn,(An)+: 1101 DDD 110 011 AAA
```
No extension word.

## Same MASK shape, combining R0060's own opmode with R0063's own
ea-mode

`AM_CPU_OPCODE_ADD_L_DN_PI_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_DN_PI_MATCH
= 0xD198` (opmode `110`, long `Dn,<ea>`, same as R0060's own
`0xD190`; ea-mode `011`, postincrement, the identical `+0x08` step
R0063 already used deriving `0xD098` from `0xD090`). Verified via
direct bit construction and cross-checked against Musashi's own
opcode-table row (the general `add 32 re .` catch-all, allowed-ea
legend `A+-DXWL...` — the `+` letter confirms postincrement as a
legal destination class too).

## Ordering: this project's own established convention, applied not
re-derived

The read-modify-write happens at the address register's OWN CURRENT
value — the SAME address for both the internal read and the final
write, exactly as R0060's own plain-indirect handler already does.
The address register is incremented by 4 ONLY AFTER the WRITE (the
LAST of the two Memory operations) succeeds. This extends the "cpu
completely untouched on any failure" invariant to the address
register too, consistent with R0029's/R0030's/R0063's own already-
established convention — deliberately chosen by this project (not
necessarily identical to Musashi's own internal C timing, where the
postincrement side effect is bound to effective-address computation
itself, ahead of the actual bus access).

## Three distinct outcomes, each with its own dedicated test

(a) the destination READ fails — `cpu` and the address register both
untouched; (b) in this project's own flat Memory model, a genuinely
separate "read succeeds, write fails" scenario does not exist (read
and write share one bounds check at one address) — documented
explicitly via a dedicated test that confirms the success path
instead, mirroring R0060's own equivalent finding rather than
fabricating a scenario that cannot occur here; (c) success — `Dn`
unchanged (pure source), Memory holds the sum, the address register
is incremented by 4.

## CCR

Identical formula to R0060's own finding, unaffected by the pending
increment — re-confirmed via a full four-quadrant boundary matrix.

## PC advancement

`pc += 2` (opcode word only) — postincrement has no extension word
either.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement-read/Dn,Dn rows (different ea-mode or opmode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 59th consecutive
Release. `write_address_register` (R0029/R0063) is reused unchanged,
now combined with a read-modify-write for the first time — a
data-flow-level composition of two already-proven mechanisms (R0060's
own read-modify-write shape, R0063's own postincrement-on-success
ordering), not a new subsystem relationship or dispatch shape.

## MILESTONE THIS RELEASE COMPLETES

With this Release, ADD's own Postincrement matrix is fully complete
at `.L` size, both directions.

## What remains deferred

`ADD.B/W (An)+,Dn`/`Dn,(An)+` (byte/word waves, including the A7
byte-size exception, not yet re-confirmed for ADD); every other
addressing mode for ADD; SUB/CMP/AND/OR/EOR's own `<ea>` support;
every other non-MOVE instruction family's own addressing-mode
support; JMP, JSR.
