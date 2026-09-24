# R0499 — DTP Research Release I: the architecture decision and the final report

**OPENED 2026-09-24**, the last release of the Deterministic Temporal
Parallelism research track (Francesco's brief, `docs/research/dtp/00_brief.md`,
§17 letter I and §22). Releases A–H are frozen; this one **recommends** — the decision is
Francesco's (Manifest §6.3; the brief's §1).

Revision 5; four blind Gate 2 attempts — three FAIL on the document and
**attempt 4 PASS WITH CONDITIONS on revision 4**, its seven repairs
applied here and none of them touching a figure, a citation or the Gate.
**Four reviewers, four independent routes to Gate B on the record.**
**No `src/` change, no ADR, no Roadmap edit** — the track's terms, and
this release keeps them.

## Gate 0 — dependency analysis

None owed: this release makes no measurement and introduces no mechanism.
Its inputs are the eight frozen documents and nothing else, and the one
discipline that applies is the track's own (DTP-1's environment-and-class
rule for every figure; DTP-3/4/5/6/9's citation rules). Gate Model
Policy: escalated, as the whole track has been — the blind Gate 2 on the
named `gate-architecture-review` subagent. *(Model in force: Opus 5 (1M
context); rule 14.)*

## Gate 1 — what this release produces

`docs/architecture_decision.md`, the brief's §22 report in full: the
executive conclusion, the S2′ interpretation, the machine temporal model,
the subsystem matrix, the dedicated MC68000 and HAL/execution
conclusions, the dependency graph and slack map, the synchronisation
budget, the candidate architectures, the adversarial findings, the
fourteen §23 questions answered one by one, and **the final decision**.

## The decision this research recommends

*(For Francesco's approval. Manifest §6.3 and the brief's §1 keep final
architectural authority with him; the brief's own closing instruction is
that the V0.2 Roadmap is defined together. This release recommends.)*

> **Gate B — reusable same-core temporal paradigm: temporal ownership is
> broadly useful, but multicore execution is not justified.**

With one qualification the record forces: *"same-core temporal paradigm"*
must not be read as *deferral pays on one core*. R0486 measured deferral
alone as a **cost** of 1.4 % (`busy_real`) and 2.3 % (`busy`); what is
reusable is **temporal-ownership analysis**, which is what makes a skip, a
fill or a coarser representation provably safe.

**Gate A rejected**: the *opportunity* is Denise-specific, but the
*mechanism* is not — the same analysis produced a machine-wide graph, a
candidate classification and a determinism proof for two non-Denise
candidates.

**Gate C rejected on economics, not on architecture, and with its
condition named**: two candidates (the blitter's per-slot work across
cores, the presentation worker) carry **proofs of exactness** — the
blitter's under R0494's I1–I3 and **conditional on R0490's untested
same-core argument**, the presentation worker's on three platform
properties and not on I1–I3 at all — and neither is economically
justified — the blitter's worst case
is a **1–2 HOST point** loss (`parallelism_candidates.md:95`; HOST points,
never board points — brief §19 forbids the conversion by name), the
presentation worker meets ADR-0048's
measured regression, and **seven quantities have never been measured** —
the join's real cost on this A72, the `wfe` wake-up, the late fraction,
the drop rate, the A72 cluster-coherency precondition (all five needing a
released core, i.e. the SMP Bring-Up release the brief's §5 excluded),
and two that do **not**: **item 2's rate** (its instrument is specified in
R0494 §3.4 and was never built) and **the presentation worker's net Core 0
saving** against ADR-0048's regression. **The research would recommend
re-opening Gate C** once they are measured and the blitter's cross-core
form shows a gain rather than a loss; the two host-side ones are the
cheapest first step.

**Gate D rejected**: the graph has one centre and three sparse-observer
edges — one already exploited same-core, one a representation question,
one (audio) ranked last and never profiled with a sink attached. There is
no second independent domain, let alone several.

**And the need, honestly stated.** Of Francesco's two benchmarks of
2026-09-21 — *"il 100% fisso sulla demo e il 100% fisso dopo la scrittura
su disco"* — **benchmark 1 is missed**: the demo's heaviest phase reads
`ratio` 99 / 95 / 95 / 95 [M, board]. **Benchmark 2 is met**, after the
write, and dips only during the first commits
(`PLATFORM_INPUT_MILESTONE_STATE.md:220–221`). The Kickstart workload's
unpaced **1.15–1.26×** [M, board, R-PERF1] is the *thinness* of the
margin, not a miss — its minimum sits exactly on the RTF-3 bar of 1.15×,
with zero margin (`PLATFORM_INPUT_MILESTONE_STATE.md:214`). **And the deficit lies where the
candidates' work is**: for that window (frames 9250–10250,
`bplcon0=$2000`) this track's own Release A profiled the identical frames
after R0484 — **Denise 27.3 %, the blitter 14.3 %, bitplane DMA 11.2 %,
the 68000 side ≤ 10.5 %, Paula audio 9.4 %**
(`temporal_model_inventory.md:264–285`) [M, host]. So Gate C is refused
**on economics, not on the absence of a target**, and the corrected
profile refuses it more cleanly: the largest term is **Denise**, already
attacked same-core, whose cross-core form R0493 classes a representation
question and does not recommend; the second is the **blitter**, whose
worst case is a loss with a join nobody has measured; bitplane DMA and
the 68000 side are Class A and immovable; **audio is fifth**, and R0493
ranks it last. *(Three revisions argued this limb wrongly and the blind
Gate 2 caught each: the R0375 stage's speed, which R-PERF1 forbids
quoting; then R-PERF3's polling loop, which is a different phase; then a
pre-R0481 profile that the repository's own later measurement
supersedes.)*

## Gate 2 — blind review

`docs/gate2_blind_review.md`. **Attempt 4: PASS WITH CONDITIONS**, all
seven conditions applied as revision 5 — the Reads block's stale
uniqueness claim, the citation pass's stale date, **R0499-OQ1 filed in
both live registers** (it had been announced as an open item and entered
in none), the need limb's conflation of the two benchmarks, HOST points
unqualified in one mirror, §7's slack map without locators, and the
header's revision history. Every finding verified at source before it is
applied, as through the whole track. The reviewer also concluded that
**no new ADR is owed by R0499** — Manifest §7.5's triggers are untouched
and the release makes no `src/` change — and this release adopts that
conclusion rather than defaulting to it.

## What this hands to the V0.2 Roadmap

1. The recommendation, with Gate C's **seven** measurements as a
   **stated payoff test** — two of them host-side, needing no second core — which turns "an SMP bring-up release" from an ambition into a
   research-driven proposal.
2. The instrument: temporal-ownership analysis, the graph, and I1–I3,
   which apply to any future candidate the Roadmap creates (ECS, AGA and
   a faster CPU are all out of scope today and all would change the slack
   map).
3. **Three questions for the V0.2 session, all his**, as the state file
   §1 collected them: how the Roadmap should name research releases
   (DTP-2 — Roadmap §6 does define Research and R0455 is a precedent, so
   it is a placement question and not a void); where this milestone sits
   relative to Historical Validation; and what *"1.0× fixed on real
   software"* becomes as a Roadmap criterion — which bears on the report's
   own need limb, because the demo's heavy phase misses it today —
   **benchmark 1**, specifically; benchmark 2 is met after the write.
4. **R0499-OQ1**, carried into `PLATFORM_INPUT_MILESTONE_STATE.md` so it
   survives this file's freeze: the same frames read `ratio` 98 on
   `r0484-bench` and 95 on `r0496-bench`, R0487 §6's 2 % margin rests on
   the earlier reading, and the three points are unattributed. Owner
   Custom Chipset; testable on the host at no board cost.

## Gate 5

After the review: freeze, and the track closes. The V0.2 Roadmap session
with Francesco follows — the brief's own closing instruction ("al termine
definiremo insieme la nuova Roadmap per Aminds V0.2").
