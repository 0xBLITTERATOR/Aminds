# R0393 — Vector 5's Missing "+", and DIVU/DIVS's Flags Investigated

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Closes:** §3.2 of the campaign brief.

The brief asks two things of DIVU/DIVS: publish the manual's maximum as
a recorded convention, and **investigate `sr` separately**. The first
was already done. The second is done here, and the answer is that there
is nothing to fix.

The release's actual defect came from elsewhere — R0388's own
specification, which named vector 5 as the outstanding twin of the CHK
bug it had just closed.

## 1. The maximum: already published, already correct

`DIVU` and `DIVS` publish Table 8-4's starred maxima — `DIVS 158
(1/0)+*`, `DIVU 140 (1/0)+*` — as kind `MAXIMUM`, base plus Table 8-1
effective-address time. Across **all 317,500 corpus cases** no
published maximum is ever exceeded (R0389's check). Nothing to do.

## 2. The defect: vector 5 never got its "+"

**ADR-0014 Decision 2, verbatim:**

> *"5 Zero Divide 38(4/3), base, the form's own "+" EA time added by
> its handler; 6 CHK 40(4/3), base, same rule"*

R0388 completed vector 6 and recorded vector 5 in its own `specs/` S-1
as *"the identical defect, one vector over"*, to be closed by the
release that owns DIVU/DIVS. This is that release.

### The addend is recovered differently from CHK's

CHK's no-trap cell is `10 + EA`, so subtracting Table 8-12 from Table
8-14 gave a mode-independent constant. **DIV's non-trapping cell is a
starred maximum**, so that trick does not apply. The EA is recovered
from the documented basic value instead:

```
EA(n) = maximum_cell->n - basic      (basic = 140 DIVU, 158 DIVS)
EA(r) = maximum_cell->r - 1          (both rows read "(1/0)")
entry = 38(4/3) + that
```

Published **EXACT, not MAXIMUM**: the starred maximum belongs to the
division, and a division by zero never performs one. Only the entry
happens, and Table 8-14's entry row carries no star.

### No oracle can see this defect

Stated plainly because it changes how much the tests are carrying:
**the reference corpus contains no divide-by-zero case at all**, in
either family. Measured, not assumed — the only vector address any
DIVU or DIVS case reads is 12, which is Address Error.

So this defect was invisible to every sweep this campaign has run, and
the hand-written tests added here are its **entire** safety net. They
cover a zero-EA form and a non-zero-EA form deliberately: a `Dn`-form
test alone passes against a handler that ignores the addend, exactly
the trap R0388 documented for CHK.

## 3. The `sr` investigation: correct wherever the manual defines it

**PRM, DIVS/DIVU, Condition Codes, verbatim:**

> *"X — Not affected. N — Set if the quotient is negative; cleared
> otherwise; **undefined if overflow or divide by zero occurs.** Z —
> Set if the quotient is zero; cleared otherwise; undefined if overflow
> or divide by zero occurs. V — Set if division overflow occurs;
> undefined if divide by zero occurs; cleared otherwise. C — Always
> cleared."*

Measured against that, case by case:

| | DIVU | DIVS |
|---|---|---|
| divergences on a **defined** bit | **0** | **0** |
| X affected (manual: not affected) | **0** | **0** |
| non-overflow cases | 755, **all agree** | 356, **all agree** |
| divergences, all in overflow cases | 585 | 874 |
| bits involved | **N and/or Z only** | **N and/or Z only** |

Every single divergence is `N` and/or `Z` in an **overflow** case —
precisely the two bits the manual declares undefined precisely when an
overflow occurs. Not one divergence falls anywhere else.

This model leaves N and Z untouched on overflow, on the reasoning
recorded at the site: *no data value exists to reflect*. That is a
legal realisation of "undefined"; the corpus's is another. Neither is
more correct, and R0367's S-6 forbids moving toward the oracle to raise
a percentage.

**So DIVU's 76.60% and DIVS's 65.04% are not defect measurements.**
They are the fraction of cases in which two legal realisations of
"undefined" happen to coincide. Recorded here so the figures are never
read as a to-do list — the third time this campaign has had to say so,
after CHK (R0388) and the ABCD/BTST closure the brief itself made.

## 4. Result

| | |
|---|---|
| vector 5's "+" | **applied**, DIVU and DIVS |
| zero-divide entry tests | **6 added** — the only coverage that exists |
| `sr` defect found | **none** |
| model changes for `sr` | **none** |

`verify`: **25,470 PASS, zero FAIL.** MCL68: `ALL_DONE`.

DIVU and DIVS keep their measured `sr` figures unchanged, by decision.
