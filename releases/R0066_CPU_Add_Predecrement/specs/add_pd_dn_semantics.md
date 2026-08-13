# Technical Specification — ADD.L -(An),Dn Semantics
Release: R0066_CPU_Add_Predecrement

## Objective
Derive `ADD.L -(An),Dn`'s encoding as the THIRD ADD addressing-mode
mechanism — Predecrement — mirroring MOVE's own R0033 establishment
pattern, deliberately scoped to `.L` size, read direction only.

## Encoding

```
ADD.L -(An),Dn: 1101 DDD 010 100 AAA
```
No extension word.

## Same MASK shape, ea-mode substitution

`AM_CPU_OPCODE_ADD_L_PD_DN_MASK = 0xF1F8`. `AM_CPU_OPCODE_ADD_L_PD_DN_MATCH
= 0xD0A0` (from R0059's own `0xD090`, changing ea-mode bits 5-3 from
`010` to `100` — a `+0x10` step, since the ea-mode field's own raw
contribution is `mode_value * 8`: mode 4 minus mode 2 is 2, times 8 is
0x10, distinct from postincrement's own `+0x08` step which moved from
mode 2 to mode 3). Verified via direct bit construction, and
cross-checked against the cached Musashi opcode-table row (the general
`add 32 er .` catch-all, allowed-ea legend `A+-DXWLdxI` — the `-`
letter confirms predecrement as a legal source class; the write
direction's own general row `add 32 re .` legend `A+-DXWL...` confirms
it as a legal destination class too, for R0067's own future use).

## Decrement-before-access: reused unchanged from MOVE's own R0033

The new (already-decremented) address is computed FIRST — subtracting
4 from An's own current value — and the Memory read happens AT that
new address, never the original one. This is the mirror image of
postincrement's own access-before-increment ordering (R0063).

## Failure invariant — verified by direct inspection of MOVE's own
handler, correcting an earlier unverified assumption

Before writing this Release's own handler, a Gate-0 draft of
`CPU_MILESTONE_STATE.md` incorrectly assumed the address register is
decremented even on a failed read (reasoning that the decrement
"happens before" the fallible operation). Direct inspection of
`handle_move_l_pd_dn` corrected this: the decremented address is
computed into a LOCAL variable, and `write_address_register` is only
called AFTER the read succeeds. So on a failed read, the address
register is NOT decremented — the SAME "cpu completely untouched on
any failure" invariant postincrement already follows, not a different
one. This correction was made and committed to `CPU_MILESTONE_STATE.md`
before this Release's own implementation began.

## `read_address_register`/`write_address_register` reused unchanged

Both helpers (R0025/R0029, already confirmed reusable across the
MOVE-to-ADD mnemonic boundary at R0059/R0063) are reused again here,
now at a genuinely new (predecrement) addressing mode — confirming
their own design generalizes across addressing modes, not just across
the mnemonic boundary.

## CCR

Identical formula to R0059's own plain-indirect finding — re-confirmed,
not assumed, that fetching from the decremented address changes
nothing about how the fetched value composes with ADD's own V/C/X
computation.

## A7 byte-size PREdecrement exception

NOT YET RELEVANT at `.L` size (MOVE's own R0035 finding only applies
to a byte-sized predecrement wave) — deferred explicitly to ADD's own
eventual byte/word predecrement Release, mirroring R0063's own
analogous deferral for postincrement's own A7 exception (which R0065
later confirmed transfers to ADD).

## PC advancement

`pc += 2` (opcode word only) — predecrement has no extension word
either.

## No adjacency hazard

Re-confirmed against ADDA (different opmode) and ADD's own plain-
indirect/postincrement/Dn,Dn rows (different ea-mode).

## No new ADR

Reasoned fresh against Manifest Sec 7.5 — the 62nd consecutive
Release. `read_address_register`/`write_address_register` (R0025/
R0029) are reused unchanged at a genuinely new (ADD's own,
predecrement) call site.

## What remains deferred

`ADD.L Dn,-(An)` (the write-direction mirror, R0067+); ADD's own
byte/word predecrement waves (including the A7 PREdecrement
exception, not yet re-confirmed for ADD); every other addressing mode
for ADD (displacement, indexed, absolute short/long, PC-relative,
immediate); SUB/CMP/AND/OR/EOR's own `<ea>` support; every other
non-MOVE instruction family's own addressing-mode support; JMP, JSR.
