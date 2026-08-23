# R0348 — Release-Specific Documentation

R0348 closes Table 8-11 and hands the placeholder baton on for the
fifth time. Two things are worth keeping.

## A table with nothing to disclose, recorded as a finding

Every one of the 19 forms matches its documented `r`/`w` exactly. No
exception-list entry, no numbered convention, no disclosed
simplification, no transcription flag.

The temptation is to say nothing about that — a clean batch looks like
an absence of content. It is the opposite. By this point the campaign
has accumulated TAS's indivisible bus cycle (S-2), MOVEM's extra word
(S-3), and six Class P prefetch entries across Bcc, BRA, BSR, DBcc,
JMP, JSR and MOVEM. Left unqualified, that accumulation could be read
as a systematic drift between the manual's figures and this
implementation — as though the model were quietly a few cycles off
everywhere and the entries were bookkeeping for it.

Table 8-11 is the counter-evidence. Nineteen forms, three families,
both directions, register and memory, and every printed figure is
simply true of the model as written. The divergences recorded elsewhere
are localised facts about specific instructions — a locked bus cycle
here, a transfer-loop quirk there, a branch-target prefetch — not a
drift. That is worth a sentence in the record, and it is why the test
file's own header says so explicitly rather than leaving a reader to
infer it from the absence of an exception-list function.

## The placeholder baton, and choosing a successor that lasts

`MOVE.L (An),Dn` (R0327) → `CLR.W` (R0338) → `TST.W` (R0342) →
`ASL.W (An)` (R0343) → `CMPM.W (An)+,(An)+` (R0345) → **`MULU.W (An),D0`**.

Five hops, and at each one the obligation has been rediscovered rather
than inherited cleanly. R0345 surfaced the constraint that actually
matters — the trapped-form test needs an operand access that **really
faults at an odd address**, which a byte access never does, so the
successor must be a word or long memory form. That reasoning lived only
in a release document, where the next batch had to go looking for it.

This Release writes both constraints into the test comments themselves:
the word-or-long requirement, and the reason for this particular
choice. `MULU.W (An)` belongs to Table 8-4's starred
MULU/MULS/DIVU/DIVS residue — the last batch the campaign has left.
Table 8-12's memory forms or MOVEP would have worked mechanically and
been retired two batches later, forcing another swap. Picking for
longevity means this should be the final hop.

As always the swap followed an observed failure rather than a
prediction: Gate 4 was run with the 19 rows attached and the
placeholder untouched, and failed on all three asserting call sites.
The fourth site does not assert a `kind` and so did not fail; its
comment was corrected for accuracy only, exactly as at R0338, R0342 and
R0343.
