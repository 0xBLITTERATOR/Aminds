# R0512 — the acceptance set profiled phase-anchored on the named Reference

**OPENED and FROZEN 2026-10-01**, Frozen Reference milestone, step (3):
*"on the named Reference, profile the acceptance set phase-anchored"*. A
measurement release over R0508's exporter; no machine change.

## What was added

`tools/refexport --profile FILE`: the host time of every field, accumulated
per declared stage (the stage whose anchor is the latest at or before the
field; fields before the first anchor are reported as such), written as
`P stage first_field fields mean_us max_us ratio_percent` lines and a
`TOTAL`, where `ratio_percent` is host time over the field's 20,000 µs of
Amiga time. Suite T5 (R0508's file, its own case): one `P` per stage, the
`TOTAL`, the stage's field count. 20/0.

## The profiles (`golden/<title>/profile_host.txt`)

Taken on the host, commit `4dfb947e`'s tree, Reference library
`aminds_reference` (named commit `8aa205e5`), **the three titles run
concurrently on the four cores of the development host** (aarch64, model
string not exposed) — a contended figure, ≈ 10–20 % above a solo run, kept
because the shape per stage is what step (3) asks for; the absolute baseline
the scanline machine must beat is the **board** `ratio`, not this.

| title | host ratio (whole run) | heaviest stage | lightest stage |
|---|---|---|---|
| *State of the Art* | 19.9 % of real time | pastel scenes 21.2 %, `$04C000` part 20.9 %, first dancer scene 20.3 % | end page 15.0 %, dragon 16.4 % |
| *Capricorn One* | 17.6 % | first red scene 20.2 %, picture 18.4 % | title 11.6 %, dark 12.4 % |
| *Workbench 1.3* boot | 16.6 % | boot blits 17.4 %, screen opens 17.2 % | before the boot blits 11.8 % |

One outlier: a 106 ms field in *State of the Art*'s final part (mean 3.7 ms)
— host scheduling, not the machine; the max column exists to show such
things, not to hide them.

What the shape says for the scanline machine: the blitter-heavy stages
cost 20–21 % against 12–17 % for static or display-only stages; the spread
between stages is a factor of 1.8, not of 10 — the per-clock cost of the
Reference is mostly the clock itself, as the DTP research found (R0485–R0499).
