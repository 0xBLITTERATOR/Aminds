# R0474 — why this was opened as its own release

**2026-09-20.** Recorded because §28.3 requires the boundary to be stated
before the work starts, not justified afterwards.

**It is not part of R0471 or R0473.** Both are Gate 4 ACCEPTED: the mouse moves
the Amiga's pointer, which is the acceptance they were written for. Their
objective is delivered. Folding a newly found platform defect into a release
whose evidence is complete would put unvalidated work inside a finished one —
the same reason R0473 was not folded into R0471.

**It is not R0470's either**, although R0470 chose the once-per-field cadence.
That choice was correct for its own release: a keyboard produces a handful of
bytes a second, and R0470's specification says so in the paragraph that derives
`AM_KS_FIELD_US`. The defect is not that R0470 was wrong; it is that the
cadence was never revisited when the same wire gained a device two orders of
magnitude busier. **A decision that was right when made and wrong when
inherited is a new release's subject, not an old release's error.**

**Why the counter and the cadence are one release and not two.** R0469's
precedent cuts the other way at first glance — it was opened precisely because
two counters existed that no capture could show. The difference is direction:
there, the counters were the *objective*; here the counter is the *instrument
that proves the fix*. Shipping the cadence change alone would leave the claim
"the loss stopped" resting on the absence of a downstream symptom, which is how
R0470's third sitting read a working link as a dead wire.
