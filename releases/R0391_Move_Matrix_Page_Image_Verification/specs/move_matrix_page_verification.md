# Specification — Resolving a Flagged Cell

## S-1 — Only a page image or a numbered convention lifts a quarantine

ADR-0014 Decision 5, unchanged. **A structural argument is not a page
image**, however strong: R0361 had two independent arguments for
32(6/2) and correctly refused to adopt either.

R0391 lifts the quarantine because the page image arrived, not because
the argument got better.

## S-2 — `r` and `w` hold the DOCUMENTED counts, not the performed ones

ADR-0014 Decision 1's own words. Where the page disagrees with the
number of accesses actually performed — as it does for `MOVE.L
(d16,PC),(xxx).L`, printed 5 where six reads occur — **the page wins,
because the field is defined as the documented figure.**

A future need for the performed count (the bus-trace instrument will
have one) is a **new field**, never a correction of this one. Silently
changing 5 to 6 would make the field mean two different things
depending on which cell you read.

## S-3 — An exception list entry may change nature without changing length

Before: one cell **withheld**, zero structural violations.
After: zero withheld, one **verified violation**.

Both are lists of length one and they are not the same fact. A test
that only counts entries would have passed through the change without
noticing, so the assertion names the cell and its kind.

## S-4 — A test that outlives its subject says so

Three tests here asserted a state that R0391 ended. None was deleted
and none was weakened to keep passing. Each asserts the new true state
**and records the condition that would restore the old one** — a future
withheld cell makes the dispatch-gate test fail again.

The same rule R0387 S-4 reached from the opposite direction: a fixed
sentinel rots, so make the test's subject something that can announce
its own return.

## S-5 — The corpus's silence is not agreement

The reference corpus's only case for `23FA` takes an Address Error and
never exercises the cell. When an oracle has no case for a form, the
release says so rather than letting a 100% figure imply corroboration.
