# R0499 — DTP Research Release I: the architecture decision and the final report

**OPENED AND FROZEN 2026-09-24** — the last release of the Deterministic
Temporal Parallelism research track, and with it **the track closes** (Francesco's brief, `docs/research/dtp/00_brief.md`,
§17 letter I and §22). Releases A–H are frozen; this one **recommends** — the decision is
Francesco's (Manifest §6.3; the brief's §1).

**GATE 5 FROZEN at revision 11**, on Francesco's word of 2026-09-24 that
the track's verifications are finished. Ten blind Gate 2 attempts. **Eight FAIL (attempts 1, 2, 3, 5, 6, 7, 8 and 9)**, and
**attempts 4 and 10 PASS WITH CONDITIONS**; six of the ten were
confirming reviews of an already-applied revision — **5 on six, 6 on
three, 7 on three, 8 on four, 9 on four, and 10 PASS WITH CONDITIONS**, which is why the confirming pass exists: two
of attempt 4's own conditions had not reached every mirror, and one
claim of this report was an over-reach rather than a bookkeeping slip.
All six applied as revision 6; one further finding was **refused after
verification** and the refusal recorded. **Ten reviewers, ten
independent routes to Gate B on the record — the decision has not moved
across eleven revisions, and no reviewer has ever proposed a different
one.**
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
alone as a **cost** of 1.4 % (`busy_real`) and 2.3 % (`busy`) [M, host]; what is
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
released core, i.e. the SMP Bring-Up release the brief's **§21**
excluded, `00_brief.md:804` — the track's own §5 only restates them),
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
candidates' work is** — a **structural** bridge from a board deficit to a
host profile, not the numeric conversion §19 forbids, and licensed [I] by
`mc68000_temporal_analysis.md:327–329` and
`PLATFORM_INPUT_MILESTONE_STATE.md:219` ("a valid RELATIVE proxy, checked
rather than assumed"): for that window (frames 9250–10250,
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
ranks it last. *(FOUR revisions argued this limb wrongly and the blind
Gate 2 caught each: the R0375 stage's speed, which R-PERF1 forbids
quoting; then R-PERF3's polling loop, which is a different phase; then a
pre-R0481 profile that the repository's own later measurement
supersedes; and then the conflation of the two benchmarks — benchmark 1
is missed, benchmark 2 is met after the write.)*

## Gate 2 — blind review

`docs/gate2_blind_review.md`. **Attempt 10, confirming: PASS WITH
CONDITIONS** — the first non-FAIL since attempt 4, on a document nine
reviews had worked over; its conditions were applied as revision 11 and
none touched a figure, a citation or the Gate. The reviewer **compiled
`run_guest_perf.c` itself and reproduced this release's committed control
file's `steps` digit for digit**, confirming it is genuine reproducible
data, and **audited the instrument's awk by constructing its own padded
test input** rather than taking the session's word for it.

**Attempt 9, confirming: FAIL on four**, applied as revision 10, and two
of the four were the worst of this release. **(1) A review finding
applied WITHOUT opening the source it was about.** Revision 9 demoted the
≈ 5 colour clocks from [D], writing that it is "NOT derivable from
ADR-0036 A2 as printed", on attempt 8's say-so. A2 **states** it
(`0036:1574`), **derives** it (`:1575–1578` — three unsatisfied clocks
plus ADR-0015 D4's two-clock access, parity-independent) and
**cross-checks** it against a V2 trace of 1,454 CCK over 275 bus cycles;
`:1679` restates it. The two register rows had [D] right all along; the
analysis was "corrected" into an error. This release's own rule — every
finding verified at source before it is applied — exists precisely
because a reviewer can be wrong, which attempt 5's refused `$4400` charge
had already proved. **(2) The committed instrument printed wrong numbers
silently**: its awk indexed printf-padded fields positionally, emitting
the window's end frame in the mean_ms column and the literal string
`host_ms=` in the steps column. Rewritten to parse by key, with
`LC_ALL=C`, and tested against padded input before committing.

**Attempt 8, confirming: FAIL on four**,
all applied as revision 9 — and it refuted a conclusion revision 8 had
built on attempt 7's own correction. **The claim that the `$2000` phase
also BEGINS ≈ 250 frames earlier after R0496, and that this corroborates
R0499-OQ1's hypothesis, is withdrawn.** The `r0484-bench` start is not in
the record — that capture is a partial transcription with no sample
between t = 125 s and t = 185 s — and the premise that the demo's
replayer advances on CPU work is **falsified by R0495's own frozen trace
of this demo**, which puts its row tick on **VERTB, every 4 frames**.
Only the phase's END shift is derivable, and it settles nothing.
**Attempt 8 also bounded the instrument**: its control's
**one-pass-per-build** `host_ms` difference is **4.97 points** (no
same-build repeat was taken) against the ≈ 3-point board movement
the item must explain, so the trigger now demands N ≥ 5 passes per build
with mean and spread; and the tool's phase filter did not *anchor*
windows, since `run_guest_perf` emits a fixed 250-frame grid — it now
reports phase-relative indices and **marks** the straddling first and last
as not comparable, for the reader to exclude.
**Attempt 7, confirming: FAIL on three**,
all applied as revision 8 — and one of them was substantive rather than
bookkeeping. **R0499-OQ1's two board readings are of the same PHASE
(`bplcon0=$2000`), not the same FRAMES**, and my earlier wording
explained their 5 s offset by "their boots differing" when both captures
print an identical `t=5s frame=250 pc=$00000656`. The phase runs
t=185–200 s (frames 9262–10013, printed) on `r0484-bench` and t=180–195 s
on `r0496-bench`, which prints no frame number after t=5 s at all. **An earlier wording said the phase also BEGINS ≈ 250 frames earlier and called that corroborating evidence for the hypothesis. BOTH HALVES WERE WRONG and the claim is WITHDRAWN**: the `r0484-bench` start is not in the record (a partial transcription with no sample between t = 125 s and t = 185 s, an interval that OVERLAPS `r0496-bench`'s), and R0495's own frozen trace of this demo puts its replayer's row tick on **VERTB, every 4 frames** (`releases/R0495_Demo_Audio_Gaps/docs/gate0_research.md:50–51`) — Amiga-time locked, not CPU-work locked. Only the phase's END shift is derivable, in (0, 10) s at 5 s sampling, and it settles nothing either way. The instrument was frame-anchored
and is now phase-anchored; profiling "frames 9250–10250" on both sides
would have compared different demo content. Also: `R0490 D3` is a label
R0490 does not carry (its D3 is the blitter's flush step; the Class B
verdict is §0 `:51–53` and §5 `:1003`), and the review history was stale
in three mirrors again — DTP-9's ninth.
**Attempt 6, confirming: FAIL on three**,
all applied as revision 7 — the DTP state file's §4 row left at revision
5 while its §7 row had moved on (DTP-9's **seventh** recurrence in this
release); the acceptance block still saying attempt 4's repairs landed
"as this revision"; **the host-to-board conversion surviving in §1 in its
stronger, sufficiency form** ("its expected case would cover the
deficit"), withdrawn like its weaker twin; and **a §6.4 citation defect
of my own making** — R0487 `:242` cited in both register rows for the
Workbench cadence, which is `:244`; `:242` is the demo's heaviest phase
and says the opposite of the point. Attempt 6 also **independently
upheld the refusal** of attempt 5's `$4400` fabrication charge.
**Attempt 5, confirming: FAIL on six**,
all applied as revision 6 — the two of attempt 4's conditions that had
not reached every mirror (the state file's §4 need limb and its §7 ledger
row), the brief's exclusions cited to §5 where they live in **§21**, a
board reading's t-window wrong by 5 s in R0499-OQ1's own rows, R0499-OQ1's
comparison basis restated as **identical Amiga time**, and — the one that
was not bookkeeping — **the withdrawal of this report's claim that the
HAL's cost exceeds either Class D candidate's expected gain**, which was
backwards for the blitter — the HAL's **8.3–9.1 % [I, board]** against
the blitter's expected **≈ 9–10 % [I, host]**, two different
environments, workloads and denominators, which is why **brief §19
forbids setting one against the other** — and an illegal host-to-board
conversion besides. A sixth finding, `$4400` reported as
fabricated, was **refused**: it appears twice in the record, both
predating this report — but its real defect, a figure with no citation
and no evidence class, was repaired anyway. **Attempt 4: PASS WITH
CONDITIONS**, all seven applied as revision 5 — the Reads block's stale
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
   survives this file's freeze: the same **phase** (`bplcon0=$2000`) —
   **not the same frames**, which attempt 7 corrected — reads `ratio` 98
   on `r0484-bench` (t = 185–200 s, frames 9262–10013) and 95 on
   `r0496-bench` (t = 180–195 s, no frame number printed). R0487 §6's 2 %
   margin rests on the earlier reading, the three points are
   unattributed, and the phase's **END** shift is the only
   derivable part, in (0, 10) s at 5 s sampling, and it settles nothing:
   the earlier "begins ≈ 250 frames earlier ⇒ corroborates" reading is
   **withdrawn** (the `r0484-bench` start is not in the record, and
   R0495's trace puts the demo's replayer on VERTB every 4 frames). Owner Custom Chipset; testable on the host at no board cost,
   once the demo ADF is back on this machine.

## Gate 5

After the review: freeze, and the track closes. The V0.2 Roadmap session
with Francesco follows — the brief's own closing instruction ("al termine
definiremo insieme la nuova Roadmap per Aminds V0.2").
