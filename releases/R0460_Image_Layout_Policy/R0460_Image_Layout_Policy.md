# R0460 — The image layout policy (Platform Output)

> *(R0502, 2026-09-29 — the Frozen Reference disposition sweep, Roadmap v2.0 §9B step (1): this document carries no status line. `HISTORICAL_BOOT_MILESTONE_STATE.md` :404 records **FROZEN 2026-09-12 (Gate 5, merge `19d2367b`)**, ADR-0057 RATIFIED, the sitting read valid on every pre-declared condition; `release/r0460-image-layout-policy` is merged into `main`. **Disposition: FROZEN 2026-09-12.** No other line is edited.)*

**Opened 2026-09-12**, autonomously, as the owner release of the register
row the speed-variance sitting answered
(`research/Target_Speed_Variance/reading.md`). Milestone: Historical Boot.

## Why this is its own release (Manifest §28.3)

Two of §28.3's conditions apply, and neither belongs to another release's
objective:
- **new technical specifications are required** — a build-layout policy
  the project does not have today;
- **an architectural decision modifies existing boundaries** — the
  ADR-0008 bootstrap amendment and the link-time contract of ADR-0057 D3
  (attempt 2's m-F);
- **how fast the reconstructed machine runs on the reference target**,
  which Francesco ruled is Historical Fidelity and not optimisation
  (2026-09-04), and which two binding items are read against.
  *[Corrected 2026-09-12, Gate 2 attempt 1's C-10: this bullet cited §21.4,
  which is the Audio Pipeline Architecture section and does not carry the
  claim. The §28.3 criterion stands on the first bullet and on Francesco's
  ruling.]*

It is also required by a ratified decision: **ADR-0056 A3.5** says the A3
images are built only after this reading, and that if the reading
attributes the loss to layout — it does — "the layout remedy is its own
release, merged before the A3 images are built".

## The problem, as measured

| fact | evidence |
|---|---|
| The board contributes below 0.01 % | the control read **11.058 s twice**, six boots apart |
| The model contributes nothing | identical step and CCK counts in all seven boots |
| One build flag costs **6.90 %** | `-falign-functions=64` against the same source: 3.410× → 3.190× |
| Uniform displacement costs nothing | +1 KiB and +2 KiB: 3.410×, 3.406×, 3.407× |
| The day's Kickstart image is **6.16 %** slower than its own sibling | 3.212× against 3.410×, same source, different build configuration |

So the mechanism is the **relative** placement of hot code, not its
absolute address: the A72's I-cache and branch-predictor aliasing are the
named candidates, and no counter has yet been read.

## Scope

**IN**
1. **Gate 0 research** on the Cortex-A72's instruction side, from primary
   sources (the ARM Cortex-A72 TRM and the ARM architecture reference),
   and on what GCC's layout controls actually do.
2. **A measurement matrix designed for ONE target sitting** (Francesco's
   rule: target sittings are the scarcest resource), covering the
   candidate policies and carrying **PMU attribution** — I-cache misses
   and branch mispredictions, read on the target — so that the cause is
   measured and not inferred.
3. **A policy, decided by that measurement and recorded in an ADR**: what
   the project builds with, why, and what it costs.
4. **The instrument that keeps it honest**: a per-image record of the
   layout-relevant facts, so a future release cannot silently regress it.

**OUT**
- Optimising the model. Nothing in `src/machine` changes.
- Any change to what the machine computes. The step and CCK counts must
  stay identical to the unit, and that is an acceptance clause.
- Choosing a policy from host measurements alone: the host is not the
  reference target.

## Dependencies and order

- **Blocks:** R0454's A3 images and its re-read (ADR-0056 A3.5).
- **Depends on:** nothing open. `main` carries R0449, R0454's polled path,
  R0456, R0458 and R0459.

## Acceptance (to be completed at Gate 1, pre-declared before the sitting)

1. The model's output is unchanged: the frozen R0375 guest's step and CCK
   counts identical to the unit, in every image of the matrix.
2. The sitting reads, **for each candidate in the matrix**, R0375's wall
   clock **and** the PMU counters named at Gate 1, each with its wrap count.
   *[Corrected 2026-09-12, Gate 2 attempt 2's N-4: "each candidate" could
   not be met while two candidates had no boot; they are dropped from the
   matrix instead.]*
3. The policy is chosen by that reading against a rule written before it.
4. The chosen policy's image is not slower than today's `main` build.
5. RTF-3's operational criterion (busy+output ≥ 1.15×) and D8.6's capacity
   ≥ 115 are read on the chosen policy's R-PO image.

## State

**Gate 0 DONE** (revision 2 after Gate 2 attempt 1's findings).
**Gate 1 DONE**: `specs/pmu_instrument.md` and
`specs/image_layout_policy.md`; ADR-0057 revision 2 PROPOSED.
**Gate 2**: attempt 1 FAIL (`docs/gate2_review_attempt1.md`), attempt 2
**PASS WITH CONDITIONS** (`docs/gate2_review_attempt2.md`) — nineteen
conditions and ten minors; attempt 3, a blind verification pass,
**PASS WITH CONDITIONS** (`docs/gate2_review_attempt3.md`) — twelve
conditions and ten minors, all edits. Every one applied in **ADR-0057
revision 4** and the two specifications.
**ADR-0057 RATIFIED by Francesco 2026-09-12**, the three §6.3 / Platform
Output items included. **Gate 3 in progress.**
