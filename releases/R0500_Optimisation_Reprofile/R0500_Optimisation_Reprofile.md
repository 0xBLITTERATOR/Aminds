# R0500 — O-1: re-measure before optimising

**OPENED 2026-09-24** under Manifest §28.3, by the session's own decision,
as the first release of the optimisation programme Francesco adopted the
same day (*"ok includi questo piano"*,
`docs/research/optimisation_milestone_proposal.md`). Placed **inside the
existing Historical Validation milestone** — his decision (b); **the
Roadmap is not edited and v1.5 remains current**.

Model in force: Opus 5 (1M context), per Gate Model Policy rule 14.

## Objective

**Re-rank the cost model before a single line is optimised against it**,
and discharge **R0499-OQ1** while doing so.

The programme's whole target table (proposal §2) comes from R0485 §6,
which profiled the demo's deficit window **after R0484 and therefore
before R0496, R0497 and R0498**. R0499-OQ1 is the repository's own open
claim that **R0496 moved that exact window by three board points**.
Optimising from that table without re-measuring would mean choosing
targets from figures this project itself disputes.

## Scope

- Re-profile on the **shipped** code, **phase-anchored** on
  `bplcon0=$2000` — never frame-anchored, since R0499's seventh blind
  Gate 2 established that the phase sits at different frame numbers in
  different builds.
- **N ≥ 5 passes per build**, mean and spread reported per window. The
  instrument's own control measured a 4.97-point one-pass-per-build
  difference against a ≈ 3-point effect, so a single pass cannot answer
  anything.
- Discharge **R0499-OQ1**: `b4145f57` against `b4145f57^` through
  `tools/research/oq1_grant_cadence.sh`.
- **Also profile a workload that is NOT the demo**, for the reason in
  §"What can run today" below.

## Exclusions

- **No `src/` change.** This is a measurement release, in the shape of
  R0495.
- No optimisation of any kind. O-2…O-6 are gated on this release's
  result and may be re-ordered by it.
- **No host→board conversion.** Brief §19 forbids it in either
  direction; every figure carries its environment and class (DTP-1).

## What can run today, and what cannot

**Cannot:** the demo re-profile and the OQ1 discharge both need the
**Capricorn One ADF**, which is not on this host — only `Wb13_1.adf` is.
Asked for in `NEXT_BENCH_SITTING.md`. **No board sitting is needed for
either.**

**Can, and it is not a consolation prize.** O-2 — the programme's
highest-confidence release — rests on a thesis that is *independent of
the demo*: **participants that are idle in a workload still cost host
time, because they are ticked every colour clock.** R0485's profile
records sprites quiet on 100 % of the clocks and `spr_tick` costing
1.1 % anyway, and disk + drive idle costing 4.1 % with no disk activity.
**That thesis can be tested right now on the Workbench boot**, which this
host has. If it holds there too, O-2 is evidenced on two workloads before
the demo is even available; if it does not, O-2's ranking is wrong and
this release has earned its place by saying so.

## Acceptance

1. A re-ranked cost table, every figure carrying environment and class,
   with the mean and spread of N ≥ 5 passes.
2. R0499-OQ1 attributed, or its hypothesis killed and the row updated.
3. The idle-participant thesis confirmed or refused on at least one
   workload, with the instrument's printed output committed.
