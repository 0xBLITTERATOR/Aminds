# Deterministic Temporal Parallelism — the architecture decision and the final report

**DTP Research Release I (R0499), revision 1 — 2026-09-24.** Model in
force: Opus 5 (1M context), recorded per Gate Model Policy rule 14; the
Machine Timing design-phase pin is closed and does not apply.

This release makes no measurement of its own. It is a synthesis of the
eight frozen releases A–H and it cites them by line; where a figure is
repeated here it carries the environment and the evidence class the
track's own DTP-1 requires ([D] derived, [M] measured, [E] estimated,
[I] inferred, [C] computed, [H] held open), and the release that measured
it. Nothing new is asserted.

---

## 1. Executive conclusion

**The Amiga 500's temporal structure does not contain a multicore
architecture. It contains one — and, on the platform, a second — bounded
opportunity whose exactness is proved and whose economics are not.**

Four things the research established, in the order they force the
decision:

1. **The machine has one centre, and everything is a clock away from it.**
   One clock, one bus, one register file, one chip RAM; every
   participant's edges to that centre are per colour clock or per slot
   (R0492 §0, `temporal_dependency_graph.md:61–79`). Across every row of
   the graph's immediate-causal table the limiting factor is
   **historical**, not Aminds's and not the HAL's, in every case but two
   (ibid.).
2. **Temporal slack of the kind ADR-0054 exploited exists in exactly one
   participant.** Its *existence* is historical — any participant whose
   only in-machine observer is as sparse as Denise's CLXDAT would have it
   — but **no other participant has that observation set**: every other
   chip participant has at least one output observed at a one-clock or
   same-clock deadline (R0486 §5, `adr0054_generalisation.md:262–290`;
   R0485 §7). Denise's slack's *size* is an Aminds decision (ADR-0037 D5's
   per-line publication), not a property of the hardware.
3. **Deferral by itself does not pay, and the shipped win did not come
   from it.** R0486 measured deferral alone as a **COST of 1.4 % on the host**
   (`busy_real`; 2.3 % on `busy` — `adr0054_generalisation.md:55`); ADR-0054's measured gain came from the quiet-run skip and from
   the fill that a known run extent allowed — work *removed*, not work
   *moved* (R0493 §0, `parallelism_candidates.md:64–70`).
4. **No candidate is both deferrable and independently parallelizable
   as the machine stands.** There is **no Class C candidate — not in the
   machine model and not on the platform** (R0493 §0, `:53–55`). Four
   classifications are **Class D**, each requiring a new architectural
   boundary, representation or publication mechanism *and* an SMP
   bring-up release that does not exist.

Two of those Class D candidates are **provably exact** — the blitter's
per-slot work across cores and the presentation worker — under three
invariants stated so that a design can be checked against them (R0494
I1/I2/I3). Exactness is not the obstacle. **Economics is**, and it is
unresolved in a way no document in this track can resolve:

- the blitter's cross-core form is expected to move ≈ 9–10 % of the heavy
  phase's host work — the per-slot symbols are **11.3–11.6 of the
  blitter's 14.3 host points** (`parallelism_candidates.md:178`) — and, in
  its **worst case, to LOSE 1–2 points** against today's single core
  (R0493 §2.1);
- the presentation worker meets ADR-0048's **measured regression** head on
  (+fb 115 against 117/118, `0048:22–33`);
- and **three of the quantities the decision needs have never been
  measured**: the cross-core join (R0487 5.3's [E] 40–200 ns each way is
  an estimate, not a measurement — DTP-7), the worker's wake-up from
  `wfe` (no figure in the record at all), and the late fraction — how
  often Core 0 would have to compute anyway (R0494 §4).

**And the machine does not need it.** On the board the model runs at
**3.32× real Amiga speed** (R0375, the 2026-09-24 capture) and the
governor throttles it to 100 %. The one place it does not hold is the
demo's heaviest phase — `ratio` 95 for ≈ 20 s, repaid by a 118 sprint
(the 2026-09-24 board capture, t = 185–210 s) — a deficit of about 5 %
against candidates whose best case is a single-digit gain and whose worst
case is a loss.

**The decision is Gate B** (§12), with Gate C named as reachable on a
stated and measurable condition rather than rejected.

---

## 2. S2′ interpretation — which properties of ADR-0054 are general

R0486 separates four things the shipped Denise work had fused
(`adr0054_generalisation.md` §3):

| property | general or specific | evidence |
|---|---|---|
| **Temporal ownership** — a participant owns its state between two observations of it | **general**: it is a statement about the observation set, and every participant has one (R0485 §7 enumerates all seventeen) | R0486 §3.1 |
| **The observation set is what bounds the ownership** | **general**, and it is the analytic instrument this whole track ran on | R0486 §3.2 |
| **Deferral of the owned work to the observation** | **general in kind, negative in value on one core**: a cost of 1.4 % (`busy_real`) / 2.3 % (`busy`), measured | R0486 §2 |
| **The size of the window** (a line) | **Aminds's**, ADR-0037 D5 option (b), decided at Gate 2 for state size and frame-rate coupling | R0486 §5, `0037:467, 500–508` |

The property worth carrying forward is the **first two**: temporal
ownership and its observation set. They are what let A–H say, for every
participant, exactly when its work becomes visible and therefore what may
be moved. They are an **analysis discipline**, and they have already paid
for themselves in this track — they produced the graph (F), the
classification (G) and the proof (H) that let this release decide against
multicore on evidence instead of on taste.

The property that must *not* be carried forward as a paradigm is the
third: **"defer the work" is not a performance technique on one core**,
and reading ADR-0054 as if it were would be reading the measurement
backwards.

---

## 3. Machine temporal model — the actual ownership boundaries

From R0485 (A) and R0490 (D), unchanged here:

- **Time advances only through `enter_one_cck`** — three call sites, one
  `am_timing_tick` caller, reached from four paths; **there is no chipset
  clock of its own** (R0485 E1). While an instruction executes, the CPU's
  bus cycles are what pay colour clocks.
- **Thirteen stages inside one colour clock**, ratified piecewise, with
  **two couplings running through all of them**: the write path (the CPU
  and the Copper write arbitrary registers at any clock; sprite and audio
  DMA write their own ranges through the same door) and **chip RAM** (six
  DMA readers, two DMA writers, the CPU) (R0485 E2).
- **Three coarse exits** — the line, the 64-clock sample, the field
  (R0485 E3) — and these, not the participants, are where the machine
  becomes observable to anything outside it.
- **Thirteen in-machine decoupling mechanisms already exist** (3 defer,
  6 skip, 2 reorder, 2 event) and **all are same-core**; ADR-0054 D1 is
  the only precedent that defers a participant's *work* (R0485 E4).

The ownership boundaries the machine permits are therefore: **between two
observations of a participant's output**, and nowhere else. The graph (F)
makes that concrete: of every edge in the machine, **three have sparse
enough observers to admit a run-granular form** — Denise's line run, the
blitter's run (8 clocks minimum), audio's 64-clock sample run — with
three coarser ones beside them (the CIAs' E cycle, input to the field,
the drive to the card) (R0492 §0).

Where the machine **prevents** ownership boundaries: everywhere the
centre is. The grant is decided at its own clock; register writes are
visible at zero distance; the IPL at the next instruction boundary; the
sprites' words at the clock; the beam race at 8 clocks minimum; the CIAs'
E cycle at 5. Every one of those limits is **historical** (R0492 §2.1).

---

## 4. Subsystem matrix

R0492 §3 carries the brief's §9 table for every participant, and R0493 §1
carries the classification. Rather than reproduce ninety cells, this
report states the shape and cites the rows:

| participant | temporal owner | observation point | slack | deferrability | parallelizability | class |
|---|---|---|---|---|---|---|
| Denise (playfield/sprites) | the machine, per line | the line's publication at `hpos == 0` (ADR-0037 D5); CLXDAT in-machine | **one line, 64 µs** | shipped (ADR-0054) | beyond the line: a representation question | **D**, not recommended |
| Blitter | the machine, per slot | DMACONR/BZERO polls; the D words in chip RAM | a run, ≥ 8 clocks | same-core: **B in kind, no proven gain** | cross-core: **D**, exactness proved (H) | **D** |
| 68000 | the machine, per bus cycle | every bus cycle | **zero** | none | none | **A** |
| Copper | the machine, per slot | its writes, zero to one clock | none | none | none | **A** |
| Bitplane / sprite / disk DMA | the machine, per slot | the slot | none | none | none | **A** |
| Paula audio | the machine, per 64-clock sample | the sample; AUDxIR at its own instant | 64 clocks | conditional on an `aud_tick` split | **D**, ranked last | **D** |
| CIA | the machine, per E cycle | the E cycle, 5 clocks | 5 clocks | coarse but dense in effect | no | **A/B** |
| Presentation (platform) | the HAL, per line and per field | the framebuffer flip | a field | yes | **D**, exactness proved (H) | **D** |

Sources: R0492 §3 (the full table), R0493 §1 (the classification), R0494
§2 (the two proofs). **No row is Class C.**

---

## 5. MC68000 analysis — the dedicated conclusion

**The 68000 offers no useful deterministic temporal parallelism, inside
or around it** (R0487 §8, `mc68000_temporal_analysis.md:428–430`). The
release answered all fourteen of the brief's §9 questions for the CPU and
the load-bearing ones are:

- **earliest deadline: the next colour clock**;
- **worst-case slack: zero** — the grant is decided at its own clock;
- **what forces synchronisation: every bus cycle** (grant and value) and
  **every CPU write** (distance 1);
- **is the CPU's history immutable? No** — its inputs are the machine's
  live state at each clock. It is a deterministic function of the *whole*
  machine's history, which is the serial model itself.

The one thing that could have been parallel — the instruction's internal
time — Aminds already collapsed into an atomic handler, which **removes**
work rather than creating an edge (R0492 §0). That is an Aminds
architectural choice and it is the right one; undoing it to expose
internal parallelism would add a boundary to buy back work that no longer
exists.

---

## 6. HAL / execution analysis — the dedicated conclusion

**The HAL preserves every temporal ownership the machine model permits,
and limits none** (R0491, the headline unchanged across nineteen blind
attempts). The three-way classification the brief demands:

- **Historical constraints:** the centre (§3), and every immediate-causal
  edge but two (R0492 §0).
- **Aminds architectural constraints:** the per-line publication that
  sizes Denise's window (ADR-0037 D5); the atomic instruction handler;
  the 64-colour-clock audio tap (ADR-0046 D2 — and note the track's own
  DTP-8: R0490 §3.6 had called this historical, R0491 corrected it, and
  R0492 carries the correction). Since R0498 that cadence is **also the
  machine's audio output-stage clock** (ADR-0045 A1.D1) — a coupling
  created after this track's measurements and recorded here because a
  later reader of the graph must know the constant is no longer Platform
  Output's alone.
- **HAL / execution constraints:** four crossing cadences while a guest
  runs — the line, 64 colour clocks, the field, every 32nd step — plus
  the wait hook and the throttle-wait producer (R0491 §0). **None of them
  bounds a machine-side ownership**; they are where the machine's three
  coarse exits meet the platform.

**Opportunities the HAL preserves:** all of them. **Opportunities lost to
execution-boundary cost:** the reciprocal transfer — the HAL's share is
**8.3–9.1 % of speed and 33–41 % of headroom** on the R-PO stage's busy
guest, a **lower bound** on what the HAL costs (R0491 §4.3). That is the
budget any cross-core scheme competes against, and it is larger than
either Class D candidate's expected gain.

**Two boundaries R0491 classed E** (execution, not machine): the
keyboard's per-field visibility and the sinks' work done inside the
colour clock. Neither admits a parallel domain.

---

## 7. Dependency graph, slack map, synchronisation budget

**Graph** — R0492 in full. One centre; edges per clock or per slot;
three sparse-observer deferrable edges; **no machine edge parallelizable
today**, for a reason that is not about the Amiga at all: *one core is
released* and *the join is unmeasured* (R0492 §0).

**Slack map** — where useful slack exists:

| where | how much | who observes it |
|---|---|---|
| Denise, per line | 64 µs | the line publication (shipped) |
| the blitter, per run | ≥ 8 clocks; a heavy-phase blit is ≈ 382 clocks ≈ 108 µs of Amiga time | the DMACONR poll, ≈ 1.7 µs worst case after BLTSIZE (mean-derived, no floor) |
| audio, per sample | 64 clocks | the sample and AUDxIR |
| the platform's presentation | a field | the flip |

and where it does not: **everywhere else** — the grant, the registers,
the IPL, the Copper, the DMA slots, the beam race, the CIAs.

**Synchronisation budget** — R0494 §4, per candidate:

| candidate | hand-offs | joins | waits | locks | shared state | unmeasured |
|---|---|---|---|---|---|---|
| the blitter's D form | ≈ 99 a frame on the heavy phase, plus re-snapshots | one per flush clock, eight items | **none** (compute on a late worker) | none | the snapshot buffer, the result buffer, one counter | the per-join cost, the `wfe` wake-up, item 2's rate, the late fraction |
| the presentation worker | one queue slot per window line (256 of 312), one flag per field | one per field | none on the machine's side | none | the line queue, the per-half flag | the queue's depth in practice, the drop rate |

**The budget's shape is the finding**: both candidates need *no locks and
no waits*, which is why H could prove them exact — and both have their
cost concentrated in a quantity nobody has measured.

---

## 8. Candidate architectures supported by the evidence

Two, and only two, and both conditional:

**(1) The blitter's per-slot work on a second core** (R0493 §2.1, R0494
§2.1). Reference semantics: the same-core deferred run under R0490's eight
flush items. Exact under I1 (the snapshot and the worker's in-order
self-resolution), I2 (materialisation to the flush clock, including
BZERO's latch timing per blit shape) and I3 (the worker writes no machine
state). Conditions: the SMP Bring-Up release; a measured join; and H's two
open bounds. Expected ≈ 9–10 % of the heavy phase before the landing;
**worst case a 1–2 point loss**.

**(2) The presentation worker on a second core** (R0493 §2.2, R0494 §2.2).
Core 0 publishes each Display Representation line at `hpos == 0` and
copies it into a queue slot within ADR-0037 C3's 64 µs lifetime; Core 1
drains into the framebuffer's back half, cleans it and marks the half;
**Core 0 posts the flip**. Conditions: the SMP release; a line queue that
respects C3; and ADR-0048's measured regression beaten. It also requires
an **ADR-0052 A1.1 amendment** (the clean moves to Core 1), which this
track deliberately did not decide.

Not candidates: audio (ranked last, needs an `aud_tick` split and a
profiled run that has never been made because `run_guest_perf.c` attaches
no sink), and Denise beyond the line (a representation question, not
recommended).

---

## 9. Adversarial findings — the strongest failed hypotheses

The track's value is as much in what it killed as in what it kept:

1. **"Deferral is the win."** Falsified by measurement: deferral alone
   costs 1.4 % on the host (R0486 §2). The shipped Denise gain was the
   skip and the fill.
2. **"Denise's slack generalises to the other chips."** Falsified by
   enumeration: every other chip participant has an output observed at a
   one-clock or same-clock deadline (R0485 §7, R0486 §5).
3. **"The blitter is the obvious second core."** Survives exactness
   (R0494) and fails economics: the same-core form has no proven gain,
   and the cross-core form's worst case is a loss (R0493 §2.1).
4. **"The HAL is what is holding the machine back."** Falsified: the HAL
   preserves every ownership and limits none (R0491). Its cost is real
   (8.3–9.1 % of speed) but it is not a *boundary* — it is a bill.
5. **"There is a Class C candidate somewhere."** Falsified by sweep:
   none, in the machine or on the platform (R0493 §0).
6. **"A second core is free once the SMP release exists."** Unproven and
   unmeasurable today: cores 1–3 park in `wfe` with no release address
   (`boot.S:24–32`), releasing one is a `src/` change this track excluded,
   and the join's cost has never been measured on this hardware (DTP-7).

---

## 10. The fourteen fundamental questions (brief §23)

1. **Denise: isolated optimisation or broader mechanism?** The
   *mechanism* (temporal ownership) is broad and is this track's main
   instrument; the *opportunity* is isolated — no other participant has
   the observation set.
2. **Which S2′ properties are intrinsic?** Ownership and the observation
   set (§2). The window's size is Aminds's; deferral's value is negative
   on one core.
3. **Where does the machine permit ownership boundaries?** Between two
   observations of an output: Denise per line, the blitter per run, audio
   per sample, and the platform's presentation per field.
4. **Where does it prevent them?** At the centre — the grant, the
   registers, the IPL, the Copper, the DMA slots, the beam race, the CIAs.
5. **Does the 68000 contain useful parallelism?** No. Zero slack, every
   bus cycle a synchronisation (R0487 §8).
6. **Can CPU and chipset work be separated without changing historical
   visibility?** No: the CPU's inputs are the machine's live state at each
   clock, and its writes are visible at distance 1.
7. **Which chipset components have genuine slack?** Denise (a line), the
   blitter (a run), Paula audio (64 clocks). No others.
8. **Does the HAL preserve or obstruct?** Preserves all, obstructs none.
9. **Which constraints are historical / Aminds / execution?** §6, and the
   graph's own row-by-row classification (R0492 §2.1): historical in every
   immediate-causal row but two.
10. **Minimum synchronisation architecture?** For either surviving
    candidate: a snapshot buffer, a result buffer and one progress
    counter; **no locks, no waits** — Core 0 computes when the worker is
    late (R0494 §4).
11. **Worst-case synchronisation cost?** **Unmeasured** — the estimate is
    40–200 ns per hand-off each way [E] (R0487 5.3), ≈ 99 hand-offs a
    frame, ≈ 0.04–0.2 % of a frame; the `wfe` wake-up has no figure at
    all; the late fraction is unknown. This is the honest answer and it is
    why Gate C is not taken.
12. **Maximum useful deterministic parallelism on the Pi 4?** Bounded
    above by the two Class D candidates: the blitter's per-slot symbols,
    **11.3–11.6 of its 14.3 host points** on the heavy phase
    (`parallelism_candidates.md:178`), and the presentation's **6 + 3 of
    135** on R0491 §2's board ladder (`+fb` 129, `+fb+audio` 126 against
    `+hook` 135). **Neither is realisable without the SMP release**, and
    neither is justified by a need that exists.
13. **Is it large enough to justify the complexity?** **No, today.** The
    machine runs at 3.32× and is throttled; the only deficit is ≈ 5 % for
    ≈ 20 s of one demo; the best case is single-digit and the worst case
    is negative.
14. **Are we discovering an architecture, or isolated optimisations?**
    **An analysis discipline and two isolated opportunities.** Temporal
    ownership is the architecture the brief's §24 says it is; multicore
    is not its consequence today.

---

## 11. The brief's own principle, applied

> *Parallelism is not the architecture. The architecture is temporal
> ownership.*

This report takes that literally. Temporal ownership is established,
documented participant by participant, and it has already produced a
shipped gain (ADR-0054) and a machine-wide map. Multicore execution is
the thing §24 says it would only be *for* — a way to exploit ownership —
and on the measured evidence it does not currently exploit anything worth
the boundary.

---

## 12. FINAL DECISION — Gate B

> **Gate B — Reusable same-core temporal paradigm: temporal ownership is
> broadly useful, but multicore execution is not justified.**

**With one qualification the record forces**, and it is not a hedge:
"reusable same-core temporal paradigm" must not be read as *same-core
deferral pays*. It does not — R0486 measured it as a cost of 1.4 %
(`busy_real`) and 2.3 % (`busy`) on the host. What is
reusable is **temporal-ownership analysis**: knowing a participant's
observation set is what makes a skip, a fill, a reorder or a coarser
representation provably safe, and that is where every gain in this
project's audio and display work has actually come from.

**Why Gate A was rejected.** Gate A says S2′ is substantially
Denise-specific. The *opportunity* is (finding 2), but the *mechanism* is
not: the same analysis produced a machine-wide graph, a candidate
classification, and a determinism proof for two non-Denise candidates.
Calling the whole thing Denise-specific would understate what A–H built
and would throw away the instrument.

**Why Gate C was rejected — and the exact condition under which it is
reached.** Gate C requires domains that are architecturally *and
economically* justified. Architecturally, two are: H proved them exact.
Economically, none is, and the gap is nameable rather than vague:

| what is missing | who can supply it |
|---|---|
| the cross-core join's real cost on this A72 | the **SMP Bring-Up release** — a `src/` change to `boot.S`'s park loop, excluded from this track by the brief's §5 |
| the worker's wake-up from `wfe` | the same release |
| the late fraction — how often Core 0 computes anyway | the same release, with a released core |
| whether the A72 cores participate in cluster coherency when Aminds takes control | the execution document's Sec. 13, which registers it as unestablished (`:1217–1220`) |

**Gate C becomes the right answer the day those four are measured and the
blitter's cross-core form shows a gain rather than a loss.** Until then
choosing it would be choosing an architecture on an estimate.

**Why Gate D was rejected.** Gate D needs *multiple sufficiently
independent temporal domains*. The graph has one centre and three
sparse-observer edges, one of which is already exploited same-core, one
of which is a representation question, and one of which (audio) ranks
last and has never been profiled with a sink attached. There is no second
domain, let alone several.

---

## 13. What this release hands to the V0.2 Roadmap

Three things, and none of them is a `src/` change:

1. **The decision above**, with Gate C's four measurements named as the
   condition — which makes "an SMP bring-up release" a *research-driven*
   proposal with a stated payoff test, not an ambition.
2. **The instrument**: temporal-ownership analysis, the graph, and the
   invariants I1–I3, which apply to any future candidate — including ones
   this track never saw, because the Roadmap may change what the machine
   does (ECS, AGA and a faster CPU are all out of scope today, and all
   would change the slack map).
3. **DTP-2, the governance question Francesco owns**: how these nine
   research releases reconcile with the Manifest's release model — they
   produced documents, not code, and the Roadmap has no category for
   them. That is his call at the V0.2 session, and it is the last open
   item of the track.

---

## 14. What this report does NOT establish

- That the two Class D candidates would be slower. The worst case is a
  loss; the expected case is a gain; **neither is measured**.
- That no other candidate exists. The sweep was over the machine as it is
  in September 2026; a Roadmap that widens the machine widens the map.
- Anything about a second core's behaviour on this hardware. **No core
  other than Core 0 has ever executed Aminds code** (`boot.S:24–32`).
- Any performance figure for a parallel form. Every number in §8 is an
  expectation derived from a same-core profile, not a measurement of a
  parallel run.
