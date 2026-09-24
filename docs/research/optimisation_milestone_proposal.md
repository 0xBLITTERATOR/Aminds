# The optimisation programme — ADOPTED 2026-09-24

**Drafted 2026-09-24, on Francesco's question "possiamo usare le
informazioni recuperate dall'analisi per pianificare una milestone di
ottimizzazione sulla Roadmap?" — and his instruction to list the releases
with the detail of each intervention.**

**ADOPTED by Francesco on 2026-09-24 — *"ok includi questo piano"* — on
the recommendation this document makes in §4: option (b), the seven
releases are taken INSIDE the existing Historical Validation milestone,
and THE ROADMAP IS NOT EDITED. v1.5 remains current.**

Why (b) and not a new milestone, on the Roadmap's own words rather than
on convenience: Historical Validation's stated objective is *"Validate
the reconstructed machine against historical software"*
(`Aminds_Strategic_Roadmap_v1.5.md:573–577`), and Francesco ruled on
2026-09-04 that **holding real Amiga speed is a Historical Fidelity
requirement, not optional optimisation**. Running Capricorn One at
`ratio` 100 therefore *is* validating the machine against historical
software; it does not need a milestone of its own. This is also
consistent with his decision earlier the same day to add no new
milestone.

*(If he meant instead that the plan should become Roadmap text as a
milestone of its own, that is one instruction away and only §4 changes —
nothing in §3 depends on the placement.)*

Model in force: Opus 5 (1M context), recorded per Gate Model Policy
rule 14.

---

## 0. What the analysis actually gives us, and what it does not

The DTP track (R0485–R0494, R0499, all frozen) was asked whether the
Amiga 500's temporal structure admits **multicore** decomposition. The
answer was no, and the Roadmap consequence is settled: Gate B, no
multicore. **But the instrument built to answer that question produced,
as a by-product, the most complete same-core cost model this project has
ever had** — and *that* is what an optimisation milestone can be planned
on.

Three things it gives:

1. **A ranked cost decomposition of the phase that misses benchmark 1**
   (R0485 §6, frames 9250–10250, `bplcon0=$2000`, four merged passes,
   1,432 samples) [M, host, post-R0484].
2. **A classification of what is structurally immovable** — R0493's
   Class A — so effort is not spent where historical fidelity forbids a
   change.
3. **A measured mechanism lesson**: R0486 found that *deferral by itself
   is a **cost*** (1.4 % `busy_real`, 2.3 % `busy`, host). The Denise gain
   that shipped came from **the quiet-run skip and the fill** that
   knowing a run's extent allowed — from *removing* work, not moving it.
   **Every release below is a removal, not a deferral.** That is the
   single most valuable thing the track bought for this milestone.

Four things it does **not** give, stated before the plan so nothing below
is read as more certain than it is:

- **The profile is HOST. Brief §19 forbids converting host profiler
  points into board capacity points, in either direction.** Every target
  below is chosen on host evidence and must be *confirmed* on the board.
  No release may claim "N host points closes N board points".
- **The profile predates R0496, R0497 and R0498**, and **R0499-OQ1 is the
  live, unattributed claim that R0496 moved this exact window by three
  `ratio` points**. The ranking below may be wrong in its details today.
  This is why O-1 exists and why nothing may be optimised before it.
- **R-PERF1's 1.15–1.26× is pre-R0483** (R0491 `:567` dates it). No later
  unpaced reading of the full Kickstart workload exists.
- **There is an Amdahl ceiling on any CPU-side lever**: ≤ 10.5 % of host
  time on the demo, 16.7–20.2 % on the Kickstart screen (R0487 `:465`,
  a measured bound, host). O-3's scope is capped by it.

## 1. The target, unchanged

Francesco's benchmark of 2026-09-21, which he confirmed on 2026-09-24
stands as written — *"manteniamolo, valuteremo ulteriori ottimizzazioni"*:

> *il 100 % fisso sulla demo e il 100 % fisso dopo la scrittura su disco*

**Benchmark 2 is met** (after the write; it dips only during the first
commits). **Benchmark 1 is missed**: the demo's heaviest phase reads
`ratio` 99 / 95 / 95 / 95 [M, board, `r0496-bench`, 2026-09-24]. The gap
is ≈ 5 board points. **The milestone's objective is benchmark 1, on the
board, with no loss of historical fidelity and no change to what the
machine computes.**

## 2. The cost model the plan is built on

R0485 §6, the deficit window [M, host, post-R0484]:

| participant | host share | R0493 class / what it means for optimisation |
|---|---|---|
| **Denise** (`den_*`) | **27.3 %** | largest mass; partly attacked already (R0484, R0443). Remaining levers are real but hard |
| **blitter** (`blt_*`) | **14.3 %** | **no skip exists** — every word is real work (R0493). Code-quality lever only |
| bitplane DMA (`bpl_*`) | 11.2 % | **Class A — historically constrained. Do not touch** |
| 68000 side | ≤ 10.5 % | **Class A**, and the Amdahl ceiling |
| Paula audio (`aud_*`) | 9.4 % | gate already shipped (R0432) |
| `am_chipset_tick` self + `derive_ipl` | **8.8 %** | **stage bookkeeping — not any participant's work** |
| `enter_one_cck` + `am_timing_tick` + `current_line_length` + `settle_debt` | **7.4 %** | **same: the per-clock dispatch itself** |
| **disk (`dsk_*`) + drive idle** | **4.1 %** | **no disk activity in this phase. Pure waste** |
| copper (`cop_*`) | 2.0 % | ungated |
| **sprite DMA (`spr_tick`)** | **1.1 %** | **the profile's own §2 records sprites quiet on 100 % of clocks — and it still costs** |
| serial (`ser_*`) | 0.9 % | gate already shipped (R0434) |
| CIA (`am_cia_*`) | 0.7 % | ungated |
| everything else | 2.2 % | — |

And one figure that is **not** in that table because it is not in the
machine model at all, and is the only one in the whole analysis measured
**on the board**:

> **The HAL's execution boundary — the draw, the audio and the pacing —
> is ≈ 8.3–9.1 % of the real workload's SPEED and ≈ 33–41 % of its
> HEADROOM above real time** [I, board, R0491 `:137–146`], and R0491
> states it is a **LOWER BOUND**, since the rest of the HAL sits in the
> base.

---

## 2b. MEASURED 2026-09-24 — R0500's re-profile supersedes §2's table

**§2 above is R0485 §6, kept for the record. It is superseded by R0500's
re-profile of the shipped code**
(`releases/R0500_Optimisation_Reprofile/docs/demo_reprofile.md`), which
also found that **R0485's window no longer matches the phase**: on this
build `$2000` runs frames 8750–10000, so R0485's 9250–10250 mixes two
phases. The ranking that governs the programme is now:

| group | demo, shipped | note |
|---|---|---|
| **Denise** | **26.37 %** | still the largest single participant |
| **PLUMBING (per-clock)** | **15.66 %** of 16.45 % total | O-3's real target |
| **blitter** | **15.85 %** | rose from 14.3 %, not interpreted |
| bitplane DMA | 9.66 % | Class A |
| audio | 8.75 % | gated (R0432) and still this size |
| **O-2's idle participants** | **6.88 %** | Copper 2.22 + disk 2.10 + sprite 1.10 + serial 0.87 + CIA 0.59 |
| R0498's filter | 0.23 % | measured, 5,533,130 calls |

**The ordering of §3 stands.** An intermediate Workbench profile had
suggested promoting O-3 above O-2; the demo re-profile **withdrew that**,
because the plumbing's per-STEP part costs 10.26 points on Workbench and
**0.79 on the demo** — the deciding workload's guest sits inside blits
rather than executing instructions, and is entered 11.0 × less often.

---

## 3. The releases

Seven. One is mandatory and first; the rest are ranked by **evidence
quality × fidelity risk**, not by host share — which is why the biggest
participant is not the first thing attacked.

### O-1 — Re-measure before optimising *(mandatory, first, no `src/` change)*

**Why first, and non-negotiably.** Every number in §2 predates R0496,
R0497 and R0498, and R0499-OQ1 is the standing claim that R0496 moved
this very window. Optimising from that table without re-measuring would
be building on a figure the repository's own open item disputes.

**The intervention.** No `src/` change. Re-run the R0485 §6 profile on
the shipped code, phase-anchored on `bplcon0=$2000` (never frame-anchored
— the phase sits at different frame numbers in different builds, which
R0499's attempt 7 established), N ≥ 5 passes with mean and spread
reported per window. Re-rank the table. Then **discharge R0499-OQ1** with
the same instrument (`tools/research/oq1_grant_cadence.sh`), comparing
`b4145f57` against `b4145f57^`.

**What it needs from Francesco:** the Capricorn One demo ADF back on the
host. Nothing else — **no board sitting**.

**Acceptance:** a re-ranked table with environment and class on every
figure, and R0499-OQ1 either attributed or its hypothesis killed.

**Risk:** none. It may, however, invalidate the ordering of O-2…O-6, and
that is precisely its value.

---

### O-2 — The quiet-participant skip *(highest confidence, proven pattern)*

**The evidence.** The profile's own §2 records **sprites quiet on 100 %
of the clocks** in this phase — and `spr_tick` still costs **1.1 %**.
**Disk plus drive idle costs 4.1 %** in a phase with no disk activity.
Copper **2.0 %** and CIA **0.7 %** are ungated. That is **≈ 7.9 host
points spent on behalf of hardware that is doing nothing.**

**Why this is low-risk and not new architecture.** The mechanism already
exists and has shipped three times: **R0432** (audio quiescence gate),
**R0433** (Denise), **R0434** (serial). This release applies the *same
proven pattern* to the participants that never received it. Gate 0's
first job is to establish, per participant, what R0432–R0434 already
cover so nothing is re-done.

**The intervention, per participant.** A quiescence predicate that is
provably conservative — it may only skip when the participant's observable
state cannot change — plus a **re-arm** path proven by test, so that a
register write, a DMA enable or a medium insertion resumes it on the
exact clock it would otherwise have resumed. The existing gates' test
shape is the template.

**The fidelity argument.** Nothing that is computed changes. A skipped
clock is one in which the participant provably had nothing to compute.
This is the R0484 mechanism, which R0486 measured as the one that
actually gained.

**Expected yield:** up to ≈ 7.9 host points on this phase [E, host] —
**stated in host points and not converted**. Real yield depends on how
often the predicate holds on other workloads, which O-1's re-profile and
the Kickstart-screen profile will bound.

**Risk:** a predicate that is not conservative is a fidelity defect, not
a performance one. Each participant gets its own acceptance test with a
re-arm case and a mutation.

---

### O-3 — The per-clock stage dispatch *(second largest, and it belongs to nobody)*

**The evidence.** `am_chipset_tick` self + `derive_ipl` = **8.8 %**, and
`enter_one_cck` + `am_timing_tick` + `current_line_length` +
`settle_debt` = **7.4 %**. Together **16.2 % of the phase — the largest
single block in the table after Denise, and it is not any participant's
work.** It is the cost of *arriving* at each colour clock.

**The intervention.** Gate 0 decomposes those two groups by line and
establishes what is recomputed per clock that is invariant across a line
or a field — `current_line_length`, the IPL derivation, the stage
ordering. Then: hoist what is loop-invariant, and compute per line or per
field what does not change per clock. **No reordering of the stage
sequence** — that is ADR-0015/ADR-0016 territory and out of scope.

**The ceiling, stated up front.** R0487 `:465` bounds any CPU-side lever
at **≤ 10.5 %** of host time on the demo. This release is bookkeeping,
not the CPU, but the same caution applies: it will not be a large
multiple of its own share.

**Risk:** moderate. `derive_ipl` feeds interrupt timing; a hoist that
changes *when* the IPL is seen is a fidelity change, not an optimisation.
Gate 0 must name what may not move.

---

### O-4 — The HAL execution boundary *(the only board-measured figure, and zero fidelity risk)*

**The evidence, and why it is the strongest in the set.** R0491 measures
the draw, the audio and the pacing at **≈ 8.3–9.1 % of the real
workload's speed** and **≈ 33–41 % of its headroom above real time**
[I, board] — **and states it is a lower bound.** It is the only quantity
in this whole plan measured on the target rather than on the host.

**Why the risk is structurally zero.** It is entirely outside
`src/machine/`. Nothing here can change what the machine computes, so
historical fidelity is not on the table at all — only Platform Output
conventions, which are already a recorded class of decision.

**The intervention.** Gate 0 re-reads R0491 §3.8 and the R-PO ladder
(`step3_stage.txt`, the 2026-09-23 sitting: none 146, +hook 146, +fb 139,
+fb+audio 135, capacity 132) and identifies which of the three parts —
draw, audio, pacing — carries the recoverable share. The candidates
R0491 already names are the per-line publication path and the
framebuffer write pattern; ADR-0052 A1.4(b)'s deferred alternative (the
Normal-NC mapping) is a *recorded* alternative with a trigger already
written.

**Why it is placed fourth and not first,** despite being the best
evidenced: it is the one release here whose verification **needs a board
sitting**, and Francesco's sittings are the project's scarcest resource.
It should be batched with O-7.

---

### O-5 — Denise's remaining mass *(largest share, hardest ground)*

**The evidence.** **27.3 %**, the biggest single participant:
`den_tick` 8.7 %, `den_shift_cck` 6.5 %, `den_collide` 3.2 %,
`den_colour` 2.9 %, `den_emit` 2.7 %.

**What has already been taken, so it is not taken twice.** R0484 took the
serializer step; R0443 built the collision LUT; R0433 gated Denise. This
release starts from O-1's re-profile, not from this table.

**The intervention, in order of expected yield.**
`den_collide` (3.2 %) is the most promising: collisions are only
observable through CLXDAT, and R0429 already establishes the semantics —
if no reader has armed CLXCON or read CLXDAT, the per-clock collision
work may be skippable on the R0432 pattern. `den_colour` and `den_emit`
are per-pixel paths where the lever is the inner loop's shape, not a skip.

**Risk:** high relative to O-2. Denise is where visible output comes
from; ADR-0058's fidelity mapping and R-VID1's interlace finding are both
recent. Any change needs a frame-hash equivalence test — the harness
exists (`R0488/tools/run_frames.c`).

---

### O-6 — The blitter's inner word loop *(lowest yield per unit risk — and it may be declined)*

**The evidence, including the part that argues against doing it.**
**14.3 %**: `blt_area_word` 7.1 %, `blt_tick` 2.7 %, `blt_step` 2.2 %,
`blt_minterm` 2.0 %. But **R0493 states explicitly that no skip exists
here — every word is real work.** So unlike O-2 there is no quiescence
lever; the only lever is the quality of the inner loop.

**The intervention.** `blt_minterm` (2.0 %) evaluated per word where the
minterm is constant for the whole blit is the clearest candidate; beyond
that it is `blt_area_word`'s per-word path.

**The reason this release is listed last and may be declined outright.**
**R0496 has just changed the blitter's grant cadence** (ADR-0036 A2, one
access per 5 colour clocks instead of 8), **and R0499-OQ1 is the still-open
question of whether that change cost three board points.** Touching the
blitter before OQ1 is discharged would confound the two. **O-1 gates this
release specifically.**

---

### O-7 — The validation sitting *(the only release that needs the board for its own result)*

**The intervention.** One image carrying O-2…O-6's shipped changes,
booted against the two benchmarks and the R-PO ladder: benchmark 1 on the
demo's heavy phase, benchmark 2 after the write, and RTF-3's busy+output
≥ 1.15× (ADR-0052). Designed so **one sitting answers everything** —
Francesco's standing rule that his physical sessions are the scarcest
resource.

**Acceptance:** benchmark 1 either met or **missed with the shortfall
recorded as missed**, in board points, with no conversion from the host
figures that chose the targets.

---

## 4. Placement on the Roadmap — DECIDED (b), 2026-09-24

On 2026-09-24 Francesco declined a new milestone for the DTP track and
placed its follow-on inside **Historical Validation**. This proposal is a
different proposition — it has an engineering objective of its own
(benchmark 1 on the board) rather than being a research result being
filed — so the placement question is genuinely open, and it is his:

- **(a) A new milestone**, which needs a Roadmap **v1.6**; or
- **(b) releases inside Historical Validation**, consistent with his
  2026-09-24 decision and needing **no Roadmap edit at all**; or
- **(c) releases against the existing R-PERF rows** in the active
  milestone register, with no Roadmap involvement.

**Francesco chose (b).** The reasoning, as put to him: Every release above is a same-core
optimisation of an already-reconstructed machine with an
already-ratified architecture; none introduces a component, a layer or a
HAL contract; and "demonstrate historical correctness at historical
speed" sits inside Historical Validation's objective without straining
it. It also keeps the Roadmap at v1.5, which has been the outcome of
every structural question in this project for two weeks.

**What is NOT proposed:** no new ADR is foreseen. O-2's predicates,
O-3's hoists and O-5's collision gate are all applications of ratified
mechanisms; if any Gate 0 finds genuinely new architecture, that
release's own ADR is drafted and put to Francesco then, per §6.3.

---

## 5. What this milestone will not do

Stated so it is not asked for later:

- It will **not** pursue multicore. That is settled — Gate B — and Gate
  C's seven unmeasured quantities remain the stated payoff test for ever
  reopening it.
- It will **not** trade historical fidelity for speed. Priority order
  §7.3 puts Historical Fidelity above Performance, and every release
  above is a removal of work the machine provably did not need to do, not
  a change to what it computes.
- It will **not** soften the benchmark to fit the result. Francesco's
  instruction of 2026-09-24 is explicit: *manteniamolo*.
