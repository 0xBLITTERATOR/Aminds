# Proposed Roadmap revision — Real-Time Fidelity Recovery (three milestones at most)

**Status: APPROVED by Francesco, 2026-09-04 (Prompt 3 §1)** — RTF-1
characterisation, RTF-2 build reserve, RTF-3 entry gates and decode,
with next-event scheduling as a separate ADR; the RTF-2/RTF-3 order an
output of RTF-1; the exit criterion a declared convention with the
named trigger below. Written in the Roadmap's own voice for a Roadmap
v1.5; the Roadmap edit itself is a separate act (v1.4's own content is
still a proposal pending his approval — `dossier.md` §10a). It follows Prompt 2's four grouping rules
(measurement before spending; batch the human bottleneck; never mix
layers; fidelity work is not performance work) and Francesco's four
pre-flight conditions (no uncaptured figure carries a milestone;
identical workload or per-CCK normalisation; the M2/M3 order is an
output of M1; a numeric exit criterion with the reserve's state in it).

---

## Real-Time Fidelity Recovery

**New in v1.5.** The reference platform must hold real time. Manifest
§4.5.1 and §17.7 make frame pacing, DMA slot timing, Copper timing and
input responsiveness requirements of Historical Fidelity, first in
§7.3's order; a machine below 1.0× fails that principle, and the
"Performance is fifth" argument does not excuse it.

### Why a place of its own

The per-component cadence proposed in v1.4 ran twice (R0425's 1.82×;
the host proxy's release-by-release series in
`research/RealTime_Fidelity_Recovery/attribution.md`) and found the
budget overspent by the Denise engines above all, with the display
still unconsumed and Platform Output still to land. The v1.4 reserve
(-O3, -mcpu=cortex-a72) is spendable once. Recovery is therefore its
own work, with its own exit figure, and not something a chipset release
absorbs (§5.3, §33.3).

### The exit criterion, numbered (Research proposal; the ADR may tighten or reject it, not leave it unnumbered)

> **Recovered:** the frozen R0375 method on the reference Raspberry Pi
> 4, thermally stabilised (the BASE image run last in a session of ≥
> 10 minutes' continuous load, or after ≥ 10 minutes of the same
> workload), reports **≥ 1.25× real Amiga speed (wall clock ≤ 30.4 s
> for the 38.000 s guest) with the build reserve UNSPENT**, or the
> figure is reported **with the reserve's spent levers named in the
> number** and the milestone does not close.

1.00× is the fidelity floor (§4.5.1). The 0.25× margin is a **declared
convention**: an estimate of the largest unmeasured cost still to land
(the Platform Output path — rasterising the Display Representation,
audio output, pacing), sized from the Denise engine's own measured
idle cost on the host proxy. **Discharge trigger:** the first Platform
Output release that measures the per-CCK cost of the output path —
rasterisation of the Display Representation, audio, and pacing; at that
point the margin is re-derived from measurement and this criterion is
restated. Owner: the Platform Output work. The SMP condition below
carries the same trigger.
Until it is met, **SMP is removed from consideration** (Exec v1.4 §25:
none of the measured cost is delegable; below 1.0× a presentation
worker has no headroom to absorb variance in; and a second active
core raises the SoC's thermal load, Exec §4.5's paradox made
operational). The same convention, not a second number, is the SMP
threshold.

### Milestone RTF-1 — Characterisation (Research; one target session)

- **Entry:** R0431 frozen (done); the research branch's instrument
  images built and their build-time checks green (done, `data/images/`).
- **Content:** ONE physical session, run sheet in `attribution.md` §5:
  the BASE image first and last (the pair bounds thermal drift and
  discharges or corrects hypothesis H-P1 with the first capture); the
  four engine-exclusion images (NO_DENISE, NO_BLITTER, NO_AUDIO,
  NO_SERIAL) and NO_ENGINES (the floor: CIAs, timing, bus, CPU only);
  the two PMU images (cost class, §5 of the dossier, with the decision
  rule written before the run); the four build-reserve images (O3,
  O2_MCPU, O3_MCPU, O2_LTO) — **measured, not spent**: characterising
  the reserve is not spending it, because no release carries the flag
  until RTF-2/3 decides. Every capture: diff against the golden
  (non-empty → the image is a defect, discarded from the dataset),
  instructions and CCK totals compared, order and idle times recorded.
- **Exit (a dataset, not a speed):** the per-engine idle cost on the
  target in ns/CCK; the cost class with its PMU evidence or an honest
  "undetermined, because …"; the reserve's four figures; the host→target
  factor at HEAD; H-P1 discharged or corrected. And the **order of
  RTF-2 and RTF-3**, decided by the rule below.
- **Sessions:** 1 (about forty minutes: twelve images, each ~60 s of
  run plus boot and SD swap).
- **Owns:** no design question — Research has no Gates. It produces the
  inputs Gate 2 of RTF-2/RTF-3 will consume.
- **Does not close:** anything. It may fail (an image that does not
  boot costs its own capture and nothing else).

**The ordering rule, written before the data (Francesco's condition
3):** if RTF-1 shows the deficit is **per visit** — the idle engines'
ns/CCK dominate, IPC is low and refills or mispredictions per CCK are
high — then **RTF-3 (structure) precedes RTF-2 (build)**, because a
structural fix scales with every future component while a build flag
is a one-time constant factor, and the reserve is better held for
Platform Output. If the deficit is **instruction-bound** (IPC near the
core's width, low miss rates), **RTF-2 precedes RTF-3**, because the
compiler is then the cheapest lever and the structural work would be
tuning a loop that is already efficient per visit. If undetermined,
RTF-3 first: it is the only one whose return is measured on the host
before the session.

> **RTF-1 outcome, 2026-09-04 (`attribution.md` §7):** the machine measured
> at **0.27×** (140.4 s); Denise 86% of the per-clock cost, audio 14%,
> serial 8%; the ordering rule → **RTF-3 first** (already executing);
> the PMU event counters wrapped (cost class undetermined; repaired);
> the core ran at ≈ 1.0 GHz (VERIFY: throttle or default); **the four
> build-reserve images did not boot** — RTF-2's entry condition cannot
> be met until the cause is known and fixed in its own corrective; H-P1
> refuted; a second short session (six to seven captures) is prepared.

> **Session 2 (2026-09-04, `attribution.md` §8):** RTF-3's two gates
> measured **1.61×** on the target (from 0.27×); the reserve images
> boot with the diagnostic marker (`-O3 -mstrict-align` 1.90×) — the
> session-1 no-boot is not reproduced; RTF-2 is unblocked on that ground
> pending session 3's plain figures; RTF-3's next release is the serial
> gate (88 ns/CCK on the target, the whole remaining idle gap); the
> criterion is met for the idle guest with the reserve unspent, and a
> busy-machine frozen guest is the missing instrument.

> **Session 3 (2026-09-05, `attribution.md` §9):** the cost class is
> **instruction-bound** (IPC 2.16, misses ~0), which is exactly the
> condition RTF-1's ordering rule names for RTF-2 first among the
> unspent levers; the reserve is measured at **−16% (`-O3`) to −24%
> (`-O3 -mcpu -flto`, 2.11×)** and every reserve image boots
> (session 1's no-boot was a handling error). RTF-2's entry condition
> (a decision to spend the one-shot reserve) is the only thing
> outstanding, and it is Francesco's; its value is margin for Platform
> Output and the busy machine, since the idle criterion is already met
> at 1.70×.

> **Sessions 4–5 (2026-09-05, `attribution.md` §10–§11):** the busy
> machine measured 0.81× (below the floor) unspent and **1.30× with the
> reserve** (`-O3 -mcpu -flto`, −37.8%, golden byte-identical) — RTF-2
> meets the criterion for the busy workload, margin included, and is
> the recommended and only necessary branch of the §4.5.1 decision.
> Its exit figure is therefore MET in advance of the release: the
> release exists to make the flag set a reproducible, documented
> artifact (§30.11) and record 1.30× busy / ≈2.2× idle in its
> validation report. Opening it is Francesco's decision to spend the
> one-shot reserve.

> **ACCEPTED by Francesco 2026-09-05 (`attribution.md` §12), with a
> condition on RTF-3's closure:** before RTF-3 is closed, Platform
> Output is measured on the target with the reserve spent; if it erodes
> the machine below 1.25× (more than 0.05× of the 0.30× margin above the
> criterion), RTF-3 closure is suspended and E1's evaluation opens. E1
> is held, not opened, and is not quantifiable until a per-engine
> profiling session exists (condition; §12.3).

### Milestone RTF-2 — The build reserve (build layer only) — ACCEPTED 2026-09-05 with the RTF-3-closure condition (busy 1.30× with `-O3 -mcpu -flto`, golden byte-identical)

- **Entry:** RTF-1 complete and the ordering rule answered; Francesco's
  explicit decision to SPEND (this is the one-shot reserve of Roadmap
  v1.4 — spending it is his call, recorded in the release document).
- **Content:** exactly the flag set RTF-1 measured best among O3,
  O2_MCPU, O3_MCPU, O2_LTO (and their combination if RTF-1 measured
  it), declared under §30.11 as a reproducibility constraint (the
  toolchain, the flags, and — for -mcpu — the bound to the Cortex-A72,
  i.e. Roadmap §12's platform boundary made visible in the build);
  `guest.c`'s configuration line derived from the flags instead of the
  "built -O2" literal (R0363's rule, currently violated by any non-O2
  image). Nothing in `src/machine/` changes. If `-Werror` at `-O3`
  surfaces a warning, the warning is a finding about the code, fixed
  in its own corrective, never silenced.
- **Exit:** the R0375 golden byte-identical (a divergence is a defect
  investigated as reliance on undefined behaviour, never normalised
  away); the measured figure recorded in the cadence with "reserve
  SPENT: <flags>" in the number.
- **Sessions:** 1 (the golden run of the release image; the figure is
  already known from RTF-1 within the session-to-session variance).
- **Owns:** Gate 4 (the measurement and the reproducibility record).
  No ADR: no architecture changes. Gate 2 is a review of the §30.11
  record only.
- **Does not close:** the deficit, if RTF-1 says it is structural; and
  it CONSUMES the net Platform Output would otherwise have had — stated
  in its release document as the cost of the decision.
- **Exclusions:** any change under `src/machine/`; unity builds
  (`tests/check_bus_discipline.sh` sweeps per translation unit — LTO
  preserves that, a unity build voids it).

### Milestone RTF-3 — Entry gates and decode (execution-architecture layer; one target session shared by all of its releases)

- **Entry (amended 2026-09-04 by Francesco's decision "Confermo", on
  the question "why not apply the solution directly"):** RTF-3's
  host-side design work — Gate 0, ADR, Gate 2 — does NOT wait for RTF-1;
  it spends no reserve and stays valid whatever the session says, so it
  proceeds in parallel with the sitting (R0432, the audio gate, opened
  the same day; the Denise gate's Gate 0 in parallel). What still waits
  for RTF-1: the RTF-2/RTF-3 ORDER (which lever is spent), and the exit
  figure. For each engine gate, its owning ADR's author (Audio
  ADR-0029, Serial ADR-0031, Denise ADR-0037/0038/0039) is consulted
  through that release's own Gate 2 — Francesco's rule 4: a
  gate that changes WHEN a register bit is written is a chipset design
  question and goes to its owner as an input, not into this milestone.
- **Content, one release per layer-consistent change, all
  semantics-preserving, sharing ONE validation campaign:** (a) the
  audio quiescence gate (A2) and the serial gate (A3), each with its
  observable-equivalence proof (the idle arcs are no-ops; the gate
  scalar recomputed at every register write that could change it) and
  its R0396 trace over one PAL frame at two offsets; (b) the Denise
  idle gate (A1) ONLY in the form that leaves every Display
  Representation line and every CLXDAT write identical — proven by a
  per-line memcmp between gated and ungated builds over one PAL frame
  at two DIWSTRT settings — otherwise not at all; (c) O(1) memory
  decode (D1) with the R0396 trace as its proof; (d) `claims_any` (D2)
  if and only if RTF-1's denial-loop share justifies it. (e) **Not in
  RTF-3:** next-event scheduling (E1) — it needs its own ADR under
  §6.3 (it amends ADR-0013 D1 and ADR-0015 D4/D5) and is proposed
  separately below.
- **Why one campaign for several releases (the tension with
  Incremental Progress, addressed head-on):** each release is frozen
  and verified on the host in its own right (every suite, the R0396
  trace, the memcmp), so the Incremental Progress policy is kept where
  it lives — in the release flow. Only the TARGET measurement is
  batched: the physical session is the scarcest resource in the
  project, the changes are semantics-preserving by construction, and if
  the golden diverges on the target the cause is isolable by
  recompiling subsets on the host without another session. The batch is
  of measurements, not of freezes.
- **Exit:** the numbered criterion above, or the measured figure with
  the shortfall named and the next lever identified.
- **Sessions:** 1.
- **Owns:** Gate 2 of each release owns its equivalence proof; Gate 4
  owns the campaign.
- **Does not close:** E1; the busy-machine case (every gate returns
  zero on a live display or with sound playing — only decode and the
  structural work return anything there).

### Outside the three: next-event scheduling (E1) — an ADR, not a milestone — HELD 2026-09-05, not quantifiable without a per-engine profiling session (Francesco's condition, `attribution.md` §12.3)

> *Annotated 2026-09-06: the profiling session was run (two, in fact) and **E1 is evaluated and NOT adopted — ADR-0047 D1, ratified 2026-09-06.** The recovery after Platform Output is Denise-side and output-side instead: ADR-0047 D2 (R0439, Denise out-of-window fast path), D3 (the output copy off Core 0, the display release), D4 (Q-DN-COST, only if needed), D5 (rule and order unchanged). Note also: the Roadmap (v1.3, v1.4) carries no mention of E1 — it lives only in this unmerged proposal — so no Roadmap edit follows.*

E1 changes how machine time advances (ADR-0013 Decision 1: "advanced
only by `am_timing_tick`, one CCK per call"; ADR-0015 Decisions 4 and
5). It is the only lever whose ceiling is the whole idle cost and the
only one whose return grows with every engine added; it is also the
only one that touches the engine every other decision is timed by. It
therefore needs its own ADR with documented alternatives (§7.5), a
blind Gate 2, and Francesco's ratification, and it is proposed here as
the follow-on **if RTF-3's measured figure does not meet the criterion
and RTF-1 showed the deficit is per visit**. Its two objections are
answered in the dossier (§6, E1): skipped spans contain no bus cycle by
construction, so the R0396 per-cycle trace remains the proof; and the
next-event table must be derived from the same constants the engines
use, never a second spelling.

### The decision that may be Francesco's

If RTF-1 predicts, or RTF-3 measures, that 1.25× is not reachable with
the reserve unspent, and RTF-2's reserve does not close the gap either,
the options are three — recover margin by structural change (E1),
give up real-time execution, or change the reference platform — and
all three are Historical Fidelity decisions under §4.5.1, his, each
requiring its own ADR with documented alternatives (§7.5). This Roadmap
revision does not pre-empt them; it makes the point at which they
arise a measured one.

### Suspension of further chipset releases

Recommended: **no new chipset engine opens until RTF-1 has run**
(one session; it decides the order and whether the deficit is
structural). After RTF-1, chipset work may resume in parallel with
RTF-2/RTF-3 under the Concurrent Release Protocol, because every
remaining chipset item (Platform Output's consumers; the light pen,
genlock and ECS items are out of scope) is measured by the same
cadence — but the Platform Output milestone itself, which adds the
largest unmeasured per-CCK consumer, **waits for the criterion to be
met**: landing it into a negative budget would make its own
measurement uninterpretable.

### Stopping criterion

Optimisation stops when the criterion is met with the reserve unspent,
or when the reserve is spent and the criterion is met. Beyond that,
every further lever is deferred to the moment a component's cadence
measurement shows the margin eroded again — the cadence exists so that
this Roadmap never has to guess when.
