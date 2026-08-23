# R0338 — Release-Specific Documentation

R0338 is the eighth Release of the data-rollout campaign: batch B8's
own first slice, Table 8-6's "CLR", "NEG", "NEGX", and "NOT" rows —
the first Release to leave Table 8-5 behind (B7's five slices closed
it entirely).

## A precedent that predicted its own recurrence, and did recur

R0327's own docs record (the first data-rollout batch, MOVE/MOVEA)
noted a correction: a pre-existing test used `MOVE.L (An),Dn` as its
own worked example of a "still un-attached form," and once B1 attached
MOVE's own dispatch rows, that example stopped being un-attached and
had to be swapped. That correction was written up not just as a fix
but as a disclosed pattern — an implicit warning that any future batch
attaching a mnemonic used as a test's own placeholder example would
need to repeat the exercise.

This Release is exactly that recurrence. `CLR.W` had become the test
suite's own preferred "still un-attached" example sometime after
R0327's own fix (most likely chosen specifically because CLR was, at
the time, comfortably far from being attached — Table 8-6 was not
scheduled until deep into the campaign). This Release's own Gate 0
found the reuse mid-survey, before implementation began, and treated
it the same way R0327 treated its own discovery: not a surprise to
patch quietly at Gate 4, but a scoped, disclosed part of this
Release's own acceptance criteria from the start. Three call sites
were found and fixed (two in `test_cpu_timing_exposure.c`, one in
`test_cpu_timing_access_count.c`), plus a fourth non-failing but
factually stale comment in a determinism test that described `CLR.W`
as "an UNAVAILABLE form" without asserting on it directly.

## Confirming the fix actually mattered, not just applying it

Rather than assume the swap was necessary and move on, this Release's
own Gate 3 ran the full suite BEFORE applying the correction and
watched the three assertions genuinely fail — proof that the old
example really had gone stale, not just a defensive edit made on
suspicion. Only after seeing the real failures did the Release apply
the `TST.W` swap and re-run to confirm the fix. This sequencing (fail
first, understand why, then fix, then re-verify) is recorded here
because a correction applied without first reproducing the problem it
claims to fix is exactly the kind of unverified "helpful" edit this
project's own disciplines exist to prevent.

## Choosing TST.W, and what it means for B8's own next slice

`TST` was chosen as the new placeholder specifically because it is one
of the four Table 8-6 mnemonics this Release does NOT attach (NBCD,
Scc, TAS, TST all remain gated `0` after R0338). This creates an
obligation for whichever future Release finally attaches TST's own
dispatch rows: it will need to repeat this exact exercise a third
time, moving the placeholder to some other still-un-attached mnemonic.
This is noted explicitly in this Release's own Section 15 so the
obligation is not rediscovered as a surprise the way `CLR.W`'s own
staleness briefly was here.
