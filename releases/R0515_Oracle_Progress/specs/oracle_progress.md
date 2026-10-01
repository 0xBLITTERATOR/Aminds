# R0515 — the Perceptual Oracle, Progress: the rule and the whole verdict

## Anchors

The Reference's manifest declares its stages (`S name field hash`, from
`golden/<title>/stages.txt`). The compared machine declares nothing: its
stage starts are **found** — the first field, at or after the previous
found anchor, whose rows equal the Reference's anchor field's rows. A
static anchor frame that recurs (the white end page) is found at its first
occurrence after the previous anchor, which is where the stage starts.

## Drift and its bound (Manifest §17.8, "bounded relative to the stage's length, derived from §17.3's error model")

`drift_k = found_k − A_k`. The compared machine's per-line time estimate
carries a relative error **ε** (§17.3: the CPU's line budget and debt);
over the fields from the first anchor to anchor k that error can move the
stage start by at most `ceil(ε · (A_k − A_0))` fields — the bound. A stage
not found within the bound of its expected place is **NOT REACHED**: fail.
**ε is a parameter the compared machine states with its derivation**; the
Reference's is 0 (exact positions), and the Scanline Skeleton's release
derives its own before any comparison of that machine is a verdict. With
ε = 0 the bound is 0 at every stage: a stage reached a field early fails —
the Roadmap's fourth broken build.

## Workbench: reachability plus quiescent identity

The same anchor rule gives reachability; `--quiescent N` then requires the
last N fields of both streams to be identical to each other and to
themselves, row for row.

## The whole verdict

After Progress, the frame rule (R0513) runs **per stage at that stage's
drift** — the pairing §17.8 prescribes — over the stage's fields in the
Reference, minus the fields a next stage that starts early (within its
bound) has taken from it in the compared stream: those are **lost** to the
drift and reported as such, never counted as failed rows and never hidden.
Audio (R0514) runs on the same field cut. The verdict is PASS only when
every stage is reached within bound, no field fails the frame rule, the
audio rules hold and, for Workbench, the quiescent frames are identical.

O-DRIFT (R0513) is closed by this: the drift is never searched for; it is
measured at each anchor and judged against the bound before it pairs
anything.
