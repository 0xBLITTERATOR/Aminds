# R0371 — Reference-vector baseline, captured BEFORE the change

Taken so that S-4's central claim — that committing a side effect before
rather than after a **successful** access is unobservable — is checked
against measurement instead of being asserted. Every family below must
either hold its figures or improve; a family that gets worse is a
counterexample to S-4 and stops the release.

Counts are cases agreeing, out of 2,500 per family.

| family | registers | sr | memory | cycles |
|---|---|---|---|---|
| ABCD   | 2500 | 1777 | 2500 | 2500 |
| ADD.b  | 2500 | 2500 | 2500 | 2500 |
| ADD.l  | 2339 | 2500 | 1564 | 1564 |
| ADDX.b | 2500 | 2500 | 2500 | 2500 |
| ADDX.l | 2238 | 2500 | 1671 | 1671 |
| ADDX.w | 1683 | 2500 | 1683 | 1683 |
| ASL.w  | 2400 | 2500 | 2221 | 2221 |
| BTST   | 2500 | 2500 | 2500 | 2442 |
| CMP.l  | 2277 | 2500 | 1547 | 1547 |
| LSR.b  | 2500 | 2500 | 2500 | 2500 |
| MOVE.w | 2080 | 1896 | 1013 | 1013 |
| NBCD   | 2500 | 1506 | 2500 | 2500 |
| NOP    | 2500 | 2500 | 2500 | 2500 |
| SBCD   | 2500 | 1879 | 2500 | 2500 |
| Scc    | 2500 | 2500 | 2500 | 2500 |
| SUBX.b | 2500 | 2500 | 2500 | 2500 |
| SUBX.l | 2224 | 2500 | 1673 | 1673 |
| SUBX.w | 1646 | 2500 | 1646 | 1646 |

Two things this table already shows, before any change:

- The `sr` shortfalls in ABCD, SBCD and NBCD are the **V flag**, which
  R0370 deliberately does not model because the manual declares it
  undefined and no rule reproduced the corpus's behaviour.
- The `memory` and `cycles` columns of ADD.l, CMP.l, MOVE.w, ASL.w and
  the ADDX/SUBX word and long forms track their **exception** case
  counts, not arithmetic errors — which is precisely what ADR-0019 is
  about.
