# R0345 — Release-Specific Documentation

R0345 closes Table 8-9 with BRA, BSR and the sixteen DBcc forms. Two
things in it are worth keeping.

## Three cells that differ in reads, not just clocks

R0341 established outcome-dependent `EXACT` publication for Scc: a
handler picks among pre-computed constants based on real evaluated CPU
state, with the kind staying EXACT. Scc had two cells and they differed
only in `n` — its `r`/`w` were invariant, which made the mechanism feel
almost cosmetic. DBcc has **three** cells and they differ in `r` as
well: 12(2/0), 10(2/0), 14(3/0).

That raises the stakes on getting the mapping right. Picking the wrong
cell for Scc would have misreported clocks; picking the wrong one for
DBcc misreports **bus cycles**, which is the quantity ADR-0015 will
eventually charge against the CCK clock. So the mapping was read out of
`resolve_dbcc`'s body rather than inferred from the column headings —
and the body turned out to have exactly three success paths, one per
printed cell, which is the cleanest possible confirmation.

Reachability had to be reasoned about too. DBT's condition is
unconditionally true, so only its cc-true cell exists; DBRA/DBF's is
unconditionally false, so only its two false cells do. 14 × 3 + 1 + 2 =
45 reachable forms, and the suite covers all of them.

## An anticipated conditional that turned out false

R0326's exception list contains a line that repays close reading:

> | X-P1 | Bcc.B taken; **BRA.B (if resolver-shared)** | 10(2/0) | (1/0) | −1 read … |

It would have been easy — and wrong — to treat BRA.B as already covered
by X-P1 and move on. The parenthesis is a live condition, and it is
false: `handle_bra` does not call `resolve_conditional_branch`, because
R0021 deliberately duplicated the computation rather than modify
R0020's frozen handler. R0326 knew that (it says so a hundred lines
earlier in the same file) and wrote the conditional precisely so a
later batch would have to check rather than assume.

Folding BRA.B into X-P1 would have quietly changed what a frozen record
asserts — the thing Manifest Sec 11.2 exists to prevent. Three new
numbers were taken instead: X-P8 (BRA.B), X-P9 (BSR.B), X-P10 (DBcc
counter expired). Each cites X-P1's anticipation, so the connection is
recorded without the frozen text being reinterpreted.

One pleasant consequence: the existing `expect_recorded_difference`
helper was reusable unchanged, because its message already attributes
the difference to "the fetch-ahead S-1 does not model" — which is the
correct cause here. R0340's TAS finding needed its own helper precisely
because its cause was *not* S-1, and that distinction is still holding
up two batches later.

## A correction that is a rewrite, not a swap

R0327, R0338 and R0342 each retargeted a *placeholder* — an arbitrary
opcode standing in for "something not yet attached". This Release's
correction looks superficially similar and is categorically different.

`test_bra_is_not_part_of_the_proof_set` was not using BRA as a
convenient stand-in. BRA was its subject: the test existed to pin down
a real architectural fact R0326's own Gate 2 had asked about, namely
that `handle_bra` and the Bcc resolver are separate code paths. That
fact is still true. What expired was only its observable consequence —
"therefore BRA reads UNAVAILABLE" — and the test's own comment named
this batch as the moment it would.

Retargeting it to another opcode would have thrown away the assertion;
deleting it would have lost R0326's finding. It was rewritten to assert
the same fact in its new positive form — BRA publishes its own cell,
from its own body, and has no not-taken case at all — with the original
comment kept and an R0345 update appended beneath it. A reader still
meets R0326's reasoning, and then learns what happened to it.

As always, Gate 4 was run before touching the test, so its failure was
observed rather than assumed. It failed with exactly the two assertions
R0326 had written, which is about as clean a scheduled expiry as this
campaign has produced.
