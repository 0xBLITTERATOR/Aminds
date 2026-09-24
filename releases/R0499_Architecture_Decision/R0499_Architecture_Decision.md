# R0499 — DTP Research Release I: the architecture decision and the final report

**OPENED 2026-09-24**, the last release of the Deterministic Temporal
Parallelism research track (Francesco's brief, `docs/research/dtp/00_brief.md`,
§17 letter I and §22). Releases A–H are frozen; this one decides.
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

## The decision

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
cores, the presentation worker) are **provably exact** under R0494's
I1–I3, and neither is economically justified — the blitter's worst case
is a **1–2 point loss**, the presentation worker meets ADR-0048's
measured regression, and **four quantities have never been measured** (the
join's real cost on this A72, the `wfe` wake-up, the late fraction, and
whether the A72 cores participate in cluster coherency when Aminds takes
control). All four need the SMP Bring-Up release, which the brief's §5
excluded from this track. **Gate C becomes right the day they are
measured and the blitter's cross-core form shows a gain rather than a
loss.**

**Gate D rejected**: the graph has one centre and three sparse-observer
edges — one already exploited same-core, one a representation question,
one (audio) ranked last and never profiled with a sink attached. There is
no second independent domain, let alone several.

**And the need is absent**: the board runs at **3.32× real Amiga speed**
and is throttled to 100 %; the only deficit in the record is `ratio` 95
for ≈ 20 s of one demo, repaid by a 118 sprint.

## Gate 2 — blind review

`docs/gate2_blind_review.md`. Every finding verified at source before it
is applied, as through the whole track.

## What this hands to the V0.2 Roadmap

1. The decision, with Gate C's four measurements as a **stated payoff
   test** — which turns "an SMP bring-up release" from an ambition into a
   research-driven proposal.
2. The instrument: temporal-ownership analysis, the graph, and I1–I3,
   which apply to any future candidate the Roadmap creates (ECS, AGA and
   a faster CPU are all out of scope today and all would change the slack
   map).
3. **DTP-2**, the one governance question Francesco owns: how nine
   research releases that produced documents rather than code reconcile
   with the Manifest's release model. That is his call at the V0.2
   session, and it is the track's last open item.

## Gate 5

After the review: freeze, and the track closes. The V0.2 Roadmap session
with Francesco follows — the brief's own closing instruction ("al termine
definiremo insieme la nuova Roadmap per Aminds V0.2").
