# R0346 — Release-Specific Documentation

R0346 takes Table 8-10's JMP, JSR, LEA and PEA rows and deliberately
leaves MOVEM behind. The scoping decision is the interesting part.

## Reading the quarantine before scoping the batch

The obvious plan was 56 rows: one table, one Release, done. What
changed it was reading R0326's own frozen specification before deciding
scope rather than after. Section 8.3 of that document quarantines two
MOVEM cells in this very table and states the rule plainly: they *"may
not be attached by any batch until the User's Manual page image
confirms them, or — if the image is unobtainable — until the batch
registers a numbered convention with the proposed value below."* The
same document's proof-set exclusions add that *"MOVEM (its batch owns
the flagged cells and the mask-popcount formula)"*.

So MOVEM's Release has an architectural act to perform — settle two
quarantined cells, on the record, with numbered conventions if the page
image cannot be had. That is not the same kind of work as attaching
fixed transcribed cells, and burying it behind 28 unrelated rows would
make it hard to find later. MOVEM also carries a register-count formula
and a direction axis with different legal modes per direction.

Splitting is what Manifest Sec 6.5 and this campaign's own history
already suggest — B7 ran five slices, B8 ran five — but the reason here
is stronger than convenience: the deferred half owes a decision, and
decisions deserve their own record.

## Four forms that prefetch a target the model never fetches

The real-access survey was run across all 28 handlers before any
constant existed, and the divergence set fell out of the measurement
rather than being predicted first. Four forms document one read more
than the model performs: JMP `(An)`, JMP `(d8,An,Xn)`, JMP
`(d8,PC,Xn)`, JSR `(An)`. Recorded as X-P11.

The shape of the result is itself informative. LEA and PEA match at
every single mode, and that makes sense once stated: neither transfers
control, so neither has a branch target to prefetch. The entries that
diverge are exactly the ones that jump somewhere. That is the kind of
coherence that makes a measurement believable rather than merely
passing.

## An asymmetry that is odd but not suspicious

Table 8-10 prints JMP `(d8,An,Xn)` as 14(3/0) and JSR `(d8,An,Xn)` as
22(2/2). JSR does everything JMP does and then pushes a return address,
yet documents *fewer* reads. The same holds at `(d8,PC,Xn)`.

It would have been easy to add a third flagged cell to the quarantine
list on the strength of that oddity. Gate 0 declined, on two grounds.
The cell is arithmetically and semantically possible — and X-P11 has
just demonstrated that the table accounts for JMP's prefetch in a way
the model does not, which is a plausible explanation rather than an
error. More importantly, F-10 — the research record that was reviewed
at R0325's own Gate 2, and that flagged **two** cells in this very
table — did not flag this one. Adding suspicion the primary-source
record does not carry would be fabricating knowledge in the other
direction: Manifest Sec 6.4 cuts both ways, and inventing a doubt is as
much a fabrication as inventing a value.

It rolls out as printed, with the asymmetry recorded in the source
comment, the spec, the test file and here — exactly the treatment R0326
prescribed for the MOVE to CCR / MOVE to SR asymmetry it noticed and
chose not to quarantine.
