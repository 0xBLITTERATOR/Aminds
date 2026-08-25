# R0388 — Documentation

## No new ADR

ADR-0014 Decision 2 already specified the fix, naming CHK explicitly.
This was an implementation defect against a ratified decision, not a
gap in the architecture.

## One numbered convention: X-C8

R0387 added vectors 10 and 11 to the entry-cost publisher. ADR-0014
Decision 2 says the publisher touches nothing for 10/11; the same ADR's
Future Implications allow exactly that addition, provided the release
brings "registered conventions of their own". R0387 labelled its
convention but did not number it into Decision 5's exception list.

**X-C8 — Line 1010 / Line 1111 Emulator entry cost, 34(4/3), class C.**
Basis and overturning condition as recorded in R0387 §1. Registered here
because R0387 is frozen (§11.2).

## Two debts recorded, neither discharged here

1. **Vector 5 (Zero Divide) has the same unadded "+"** as vector 6 had.
   It belongs to the DIVU/DIVS release. Named in specs/ S-1 so it cannot
   be missed.
2. **CHK's 340/340 side-effect unanimity** is evidence for the ADR-0019
   redraft, in precisely the narrowed scope its Gate 2 reviewer
   recommended. Recorded, not implemented.
