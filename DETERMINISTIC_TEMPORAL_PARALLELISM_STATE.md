# Deterministic Temporal Parallelism — research milestone state file

**OPENED 2026-09-22 on Francesco's instruction** (*"avvia questo prompt ed al
termine definiremo insieme la nuova Roadmap per Aminds V0.2"*), from the brief
*Aminds — Research Milestone: Deterministic Temporal Parallelism*, preserved
verbatim as `docs/research/dtp/00_brief.md`. **RESEARCH ONLY. No implementation
is authorised by anything in this file.**

This is a **research track that runs beside** the active Platform Input
milestone (`PLATFORM_INPUT_MILESTONE_STATE.md`); it does not replace it, and it
does not touch the Roadmap: **the milestone's Roadmap text is a DRAFT held in
§6 below, to be settled with Francesco when this track ends — the V0.2 Roadmap
is his to define, together.** (The brief's §2 says "establish the milestone";
its §24 says "do not populate the Roadmap until the architecture has been
demonstrated, specified, reviewed and approved"; Francesco's own sentence
resolves the two: the Roadmap is defined *at the end*, *together*.)

## 0. Start here

1. Manifest (normative) → this file → the open research release's document →
   its `docs/`. The Roadmap v1.5 is strategic context; its §6 defines Research.
2. `docs/guides/GATE0_RESEARCH_PROTOCOL.md` binds every source claim here.
3. Francesco's standing rule: stop only for his input (a ratification, a board
   run, or a fork the record cannot settle). A research result — including a
   negative one — is reported *while* the next release opens.

## 1. How a "research release" fits the governance (a reconciliation, recorded)

Roadmap §6: research *has no Gates, no Freeze, may fail, may be discarded*.
The brief asks for research **Releases** with *frozen historical research
artifacts*. Both hold, in this way:

- **The knowledge is Research (Roadmap §6)** and may be wrong or discarded.
- **Its record is a Release (Manifest §28)**, because a permanent, citable
  artifact is what the later architectural decision will stand on, and the
  Manifest gives permanence to Releases alone. The precedent is
  **R0455 Documentary Consistency** — a release with no code — and every
  Gate 0 record this repository already freezes inside its releases.
- Each research release therefore has: objective, bounded scope, exclusions,
  research questions, evidence sources, analysis, acceptance criteria (what
  the artifact must establish or refute), validation (the evidence-class
  audit and, where a claim is measurable, the measurement), result, unresolved
  questions, architectural consequences — and it **freezes** as a document.
  Gate 2 for a research release is a **blind review of the artifact's
  claims and citations**, not of code.
- Identifiers are sequential and permanent (§10.1). **They are assigned when a
  release OPENS, never in advance**: the plan in §4 names releases by letter.
- **This reconciliation is itself a question for the V0.2 Roadmap** (§6).

## 2. Facts the brief states, checked against the repository (§19, §20)

| brief says | repository says | disposition |
|---|---|---|
| ADR-0054 A72 second D5 reading: 28,141.0 vs 29,681.5 ms = 94.81 %, bar ≤ 96.5 % | `docs/adr/0054-…md:3`, `releases/R0446…/R0446….md:10`, `docs/gate5_reading.md` — **identical figures** | MEASURED (board), accepted |
| "current state ≈ 1.25× Amiga-equivalent" | That is R0446's **timed-stage** figure (busy+output 119 → 125, `R0446….md:10`) on a guest loop with no Kickstart. **Newer frozen measurements exist:** Workbench under Kickstart 1.3, unpaced, **1.15–1.26×** (R-PERF1, `PLATFORM_INPUT_MILESTONE_STATE.md:205`, board); **Capricorn One, heaviest phase, `ratio` 87 → 95** measured on the board after R0481, **~100 projected** after R0484 (host proxy ~5.2) | **superseded**: the baseline this track uses is the DEMO — the real workload that runs *below* real time — with its measured board figures and its host proxy stated as such |
| "S2′" as the name of the Denise deferral | The repository calls it **ADR-0054 D1/D2, release R0446**; "S2′" is the name the evaluation of 2026-09-08 gave the candidate | both names used; the ADR is the citation |

## 3. The central hypothesis (verbatim from the brief §4 — a HYPOTHESIS)

> If a portion of the machine can be described as a deterministic
> transformation of a temporally ordered history whose causal inputs are
> already sufficiently defined, and if its result is not required before a
> later architectural observation point, then that work may possess temporal
> ownership that permits deferral and potentially parallel execution without
> changing observable machine behavior.

Temporal deferral ≠ multicore execution. Four cases kept apart throughout:
deferrable but not profitably parallel; parallel in theory but without slack;
slack but too much synchronisation; parallel but architecturally unsuitable.

Every important statement carries one class: **MEASURED / DERIVED / INFERRED /
ESTIMATED / HYPOTHETICAL** (brief §19). Host figures never become board figures.

## 4. The release plan (letters until opened; §17 of the brief — illustrative, to be split or merged as the evidence says)

| letter | objective | status |
|---|---|---|
| **A** | Temporal Model Inventory — the machine's causal structure as it IS: who advances time, in what order, what each stage consumes and produces, where the observation points are | **R0485 FROZEN 2026-09-22** (six blind attempts, revision 7) |
| B | ADR-0054 generalisation — what of R0446 is general, what is Denise's, what is the implementation's | **R0486 FROZEN 2026-09-22** (seven blind attempts, revision 8) |
| C | MC68000 temporal analysis (brief §6, all of A–F) | **R0487 FROZEN 2026-09-22** (eight blind attempts, revision 9) |
| D | Chipset temporal analysis — Agnus, Copper, Blitter, Paula, CIA, and their interactions | **R0490 FROZEN 2026-09-23** (eighteen blind attempts: seventeen FAIL, then PASS WITH CONDITIONS on revision 18; revision 19) |
| E | HAL / execution-boundary analysis, with the mandatory three-way classification (historical / Aminds / execution) | **R0491 FROZEN 2026-09-23** (nineteen blind attempts: seventeen FAIL, PASS WITH CONDITIONS at 18 and at the confirming 19; revision 20 frozen). Headline unchanged since attempt 1: the HAL preserves every ownership A–D found and limits none |
| F | Unified temporal dependency graph | **R0492 FROZEN 2026-09-23** (six blind attempts: five FAIL — 7 / 2 / 1 / 2 / 1 blocking — then PASS WITH CONDITIONS on revision 6, applied as revision 7) |
| G | Parallelism candidate analysis — classes A–E | **R0493 OPEN 2026-09-23** — revision 5 under blind review (attempts 1–4 FAIL: 6 / 3 / 2 / 3 blocking, applied — no Class C; four Class D classifications, three of them worker candidates) |
| H | Determinism and synchronisation proof — adversarial | not opened |
| I | Architecture decision — Gate A/B/C/D, the final report (brief §22) | not opened |

## 5. Exclusions in force for the whole track (brief §21)

No multicore implementation, SMP infrastructure, scheduler, lock-free queue,
worker-core code, coherency abstraction, task system, migration of Denise or
the 68000 to another core, speculative execution, change to the timing model,
change to historical behaviour, HAL redesign, or ADR change outside the
decision process. **No `src/` file changes under this track.**

## 6. DRAFT Roadmap milestone text — for the V0.2 discussion, NOT applied

> ## Deterministic Temporal Parallelism (research milestone)
> Determine whether, and to what extent, the temporal structure of the
> Amiga 500 OCS permits deterministic parallel execution of Aminds machine
> components without changing observable behaviour or allowing
> synchronisation, communication, waiting, serialisation or execution-platform
> overhead to dominate the useful performance gain. A research milestone, not
> a commitment to multicore implementation; decomposed into small releases,
> each with one bounded question, one concrete result, explicit exclusions and
> evidence requirements, and a frozen artifact. A negative result is a valid
> result.

Open questions for that discussion, collected as the track runs: (1) how the
Roadmap should name research releases (§1 above); (2) where this milestone sits
relative to Historical Validation; (3) what "1.0× fixed on real software" — the
benchmark Francesco set on 2026-09-21 — becomes as a Roadmap criterion.

## 7. Ledger

| release | objective | status |
|---|---|---|
| **R0491** | Research Release E — the HAL and the execution boundary | **FROZEN 2026-09-23.** `docs/hal_execution_boundary.md` revision 20 (attempts 1–17 FAIL, 18 and 19 PASS WITH CONDITIONS applied, `docs/gate2_blind_review.md`): eleven HAL boundaries (line, field wrap, 64-clock sample, field hook, throttle-wait producer, 32-step drain, step, status line — which also READS machine state every 5 s — stop points, the wait hook `hal_wait_cb` — audio producer + input poll on every platform spin, machine time stopped — and the bring-up stages, HAL code writing COLOR00 and elapsing the machine itself before any guest runs); INTO the machine, while a guest runs, nothing crosses finer than the 32-step drain (one clock per step under STOP); the wait hook posts input at a third grain carrying no machine time; on the board the draw, audio and pacing cost 12 of 135 capacity points of the R-PO busy guest — the 854-byte `k_guest_image_busy` timed by R0375's method (6/3/3, R0467's ladder of 2026-09-17 — not the whole HAL; on the real workload those three parts are ≈ 8.3–9.1 % of speed and ≈ 33–41 % of the headroom above real time — a LOWER BOUND on the HAL's share, the rest of the HAL sitting in the base — [I] by the reciprocal across R-PERF1's with-HAL, pre-R0483 115–126 range); **the HAL preserves every ownership A–D found and limits none**: the blitter's Class B run crosses no HAL boundary except chipset reset (flush item 8), which the field hook's /KBRST raises — an event of the whole machine, not a shortening of the run; Denise's line ceiling is the MODEL's (`den_flush` at `hpos == 0` inside `am_chipset_tick`, sink-independent) — ADR-0037 D5 / ADR-0054 D1, Aminds-architectural, carried to F/G; the audio output queue is ≈ 41 ms of OUTPUT slack with no production slack at the sample; two §8 E boundaries documented separately — the keyboard visible per field where ADR-0034 D2 ratifies per scanline (Aminds-architectural; the pointing family's field cadence is ratified by ADR-0034 A1 item 9) and the sinks' presentation work done synchronously inside the colour clock (execution; its cost is the draw's 6 in-clock, the audio's 3 — tap + B4's producer, undecomposed — and the governor's 3 after the step, 12 in total; exec doc Sec. 7/18.2 own moving it, in the SMP release); chipset reset (flush item 8) is reachable from the field hook's /KBRST — the one machine-wide event a HAL boundary can raise; one core runs Aminds (`boot.S:24–32`), so F-D7's join latency cannot be measured without a boot-path `src/` change (DTP-7); a Class D form's only shape under exec doc Sec. 6.1 is compute-or-adopt, its standing under Sec. 10 open; DTP-8 decides the 64-clock cadence Aminds-architectural against R0490's wording |
| **R0492** | Research Release F — the unified temporal dependency graph | **FROZEN 2026-09-23.** `docs/temporal_dependency_graph.md` revision 7 (attempts 1–5 FAIL, attempt 6 PASS WITH CONDITIONS applied, `docs/gate2_blind_review.md`): one clock, one bus, one register file, one chip RAM at the centre, every participant's edge to it per clock or per slot; three deferrable edges with sparse observers (Denise's line-run — bounded by ADR-0037 D5's decision; the blitter's run — bounded by the software's reads, 8 clocks measured minimum; audio's sample-run — 64 clocks by ADR-0046 D2), three coarser ones (the CIAs' E cycle, input to the field, the drive to the card) and three Class B participants declined on mass (the CIAs, the disk, the serial); the parallelizable-deferrable category EMPTY of machine edges for two reasons (one core; the join unmeasured) — the platform's presentation work R0491 called "a Class C form" for its independence, in the graph's terms conditionally parallelizable (the brief's Class D; R0492 §2.3); four conditionally parallelizable edges (the blitter's and audio's per-slot work under compute-or-adopt after an SMP release; Denise beyond the line under a new representation; the presentation work off Core 0 — the one candidate touching no machine ownership, conditional like the rest); everything else non-parallelizable — the forbidding ORDERING historical in every case, with four notes classed otherwise by R0490 (the register file's one-structure rendering and the IPL's two derivation points architectural; the sprites' and bitplane's parallelizability verdicts execution); the derived work unit "the run between two observations of a sparse observer"; §9 consolidated across candidates; §11's slack fixed per candidate for G |
| **R0493** | Research Release G — the parallelism candidates, classes A–E | **OPEN 2026-09-23.** `docs/parallelism_candidates.md` revision 5 (attempts 1–4 FAIL, `docs/gate2_blind_review.md`): the §11/§14 cost model applied to F's edges — two terms estimates, the join a hypothesis, so every speedup is a bound [I]/[E]; **no Class C anywhere; four Class D classifications, three of them worker candidates**: (1) the blitter's per-slot work across cores under compute-or-adopt — ≈ 3.9 µs host / ≈ 20 µs board [E] per blit (11.6 % of 823 ms per 250-frame window over 99.08 blits) against a 382-clock ≈ 108 µs blit whose first observer — the DMACONR poll, ≈ 1.7 µs after BLTSIZE at the mean grant cadence (a mean-derived bound; no minimum in the record), ≈ 11 µs on average — needs BZERO only, ≈ 9–10 % of the heavy phase as an expected-case upper bound before the landing; in the worst case a loss of ≈ 1–2 points (the flush set's tests) plus the hand-offs, against today's Core 0; two open items for H (the beam race's 8 clocks and the first poll against the worker's wake-up; the rate of a write INTO a pending range — no cpu → blt row exists on heavy, and the 4-plane row bounds nothing without a 4-plane blit extent); (2) the platform's presentation work — 12 of 135 points on the busy guest [M, board], reclassed D because ADR-0037 C3 borrows the Representation for one line (64 µs) and names the line queue a Platform Output ADR's, and because the one measured attempt to move the draw off Core 0 (ADR-0048's DMA copy) regressed, +fb 115 vs 117/118; the blitter's SAME-core deferral B in kind with no proven gain (R0486 §2); audio B on the same core and D across cores, ranked last — its fetch-and-volume mass bounded only above, < 4.7 points [I], its mix never executed in the profiled run (no audio sink in `run_guest_perf.c`), the split a host measurement not yet made; Denise beyond the line D on the representation, not recommended; no candidate an implementation recommendation on this evidence |
| **R0490** | Research Release D — the chipset's temporal dependencies as they happen | **FROZEN 2026-09-23.** `docs/chipset_temporal_analysis.md` revision 19; instrument `tools/run_chipdep.c` (DMA accesses by owner via renamed accessors, the CPU by bus trace, RAW/WAR distances per participant pair, register frontiers, the blitter's DMACONR/BZERO states, the D pipeline's occupancy — every figure the text uses printed by the instrument). **D1 [M, host]:** the blitter's DATA coupling to the display is ≥ 36,756 clocks on the heaviest phase (half a frame) and its only sub-line race is a beam race measured once on the Workbench boot (8 clocks, 14 events in one frame of 1,000); its TIMING coupling to the CPU is per slot (three denials, BLTPRI = 0 in every busy step). **D2 [D]:** the blitter splits into the slot stream (per clock, Class A, 2.7 host points) and the per-slot work (Class B, run-granular, ≈ 11–12 points) under an eight-item flush set — chip-RAM reads and writes against the pending ranges, DMACONR reads until BZERO is found clear (≤ 195 a frame on heavy), the end instant, register writes while busy (0.00 measured), the DMA gate, self-overlap, and reset/restart (materialise to that clock, suppress the one-word pipeline's latched write). **D3 [M]:** the Copper is the flush generator (0–54 MOVEs a frame, its Workbench lists decoded and cross-checked statically); audio is Class B with a seven-item set firing under twenty times a frame; sprites, interrupts and the register paths are Class A; disk, serial and the CIAs Class B and cheap. **Nothing established as C or D** — the join latency that would decide it is unmeasured (F-D7 [H], for H). Blind review: eighteen attempts (`docs/gate2_blind_review.md`), the last PASS WITH CONDITIONS, all applied |
| **R0487** | Research Release C — the MC68000 as a temporal subject | **FROZEN 2026-09-22.** `docs/mc68000_temporal_analysis.md` rev 9. **C1** no stage separable from commit is new: fetch placement is already an event, the internal timeline already collapsed to the boundary (ADR-0013 A3), and the early opcode read is what ADR-0035 records going stale. **C2** execute/commit separation needs rollback of intermediate state the guest's exception handler observes (per-form commits held as a convention over a MAME-derived corpus — ADR-0017 D4, ADR-0019 withdrawn, R0371) or prediction of memory values and grant clocks across chipset clocks not yet run. **C3** CPU↔chipset coupled at distance **0** (grant, value) and **1 clock** (every CPU write) — historical. **C4 [M, host]** on the demo the CPU is granted the bus once per **6.11 CCK** (heaviest phase, 579 k/s) and **4.07 CCK** (four-plane, 871 k/s), counted from the bus trace; **≥ 26.8 %** of the heaviest phase's clocks are CPU-eligible slots taken by Agnus's claimants; one grant in seven a chipset register read. **C5** the CPU side ≤ 10.5 % of host time on the demo (Amdahl 1.117×) — above benchmark 1's remaining **2 %** (board, 98) and below RTF-3's 13 %, and §§1–5 leave nothing to take even the former. **C6 [M, host]** Kickstart idle screen: 99.2 % STOP steps of one clock; the step machinery **13.5 % of host time** — a same-core Aminds cost, not on benchmark 1's path. **C7: the 68000 is Class A on historical constraints alone.** Instrument `tools/run_cpucnt.c` (bus trace, access class); eight blind attempts, 21 blocking findings in seven, PASS WITH CONDITIONS at the eighth, every figure reproduced by every reviewer |
| **R0486** | Research Release B — what ADR-0054 demonstrated, and what of it is Denise's | **FROZEN 2026-09-22.** `docs/adr0054_generalisation.md` rev 8. **B1** five general properties (P1–P5: exactness by flush-or-log-on-input; observation sites are the frontier; a known extent enables run-granular work; reset drops the history; the proof runs as an instrument); **the deferral alone was measured at a same-core LOSS** (−1.4 % busy_real / −2.3 % busy, host, the research session) and **within one measured run three quarters of the gain is the run FILL** (+1.05 % → +4.75 %), an implementation form (I6) — the board's +5.19 % was never decomposed. **B2** Denise's deferrability rests on two facts of the Amiga: the pixel pipeline reads no chip RAM (S1) and has one rarely-read back-channel, CLXDAT (S2/S4; JOYxDAT is the chip's but not the pipeline's; POTx are Paula's) — no other participant shares both; **the slack's existence is historical, its line-sized unit is ADR-0037 D5's choice.** **B3 [M, host]** the frontier moves ~314×/frame on the demo (mean run 224.6 of 226 deferrable clocks; input writes flush 2.0–7.1×/frame; **no CLXDAT read ever reaches the flush site**) and 418×/frame on the Kickstart screen (106 input-write flushes, mean run 168.7); instrument preserved in `tools/`, reproduced to the digit by four independent reviewers. **B4** the next questions are (i) a representation under which a memory-fed participant's inputs become events (G classifies), (ii) whether a line-sized history published ~314×/field pays for a core boundary (G–H). Seven blind attempts, twelve blocking findings in six, PASS WITH CONDITIONS at the seventh |
| **R0485** | Research Release A — Temporal Model Inventory | **FROZEN 2026-09-22.** `docs/temporal_model_inventory.md` rev 7: E1 time advances only through `enter_one_cck` (four reaching paths; no chipset clock of its own); E2 the thirteen-stage in-clock order and its two universal couplings (write path, chip RAM); E3 the three coarse exits, and exactly what the shipped loop reads per step; E4 thirteen in-machine mechanisms (3 defer / 6 skip / 2 reorder / 2 event) + 3 decouplings, all same-core — **ADR-0054 D1 the only precedent that defers a participant's WORK**; E5 the 68000 side ≤ 10.5 % of host time on the demo. Six blind review attempts: 14 blocking findings in five, none surviving; PASS WITH CONDITIONS at the sixth. Hands Q-B1/Q-B2 to B |

## 8. Register

| id | item | owner / trigger |
|---|---|---|
| **DTP-1** | The brief's baseline (1.25×) is superseded by the demo measurements (§2); every performance statement in this track names its environment (host / board) and its class | this track; trigger: any figure quoted without both |
| **DTP-7** | **R0487 handed Release E the cross-core hand-off measurement** (R0487 §5.3 "Release E measures it", `mc68000_temporal_analysis.md:281–282`, `:448`); **R0491 does not make it**: cores 1–3 park in `wfe` with no release address (`boot.S:24–32`) and releasing one is a `src/` change to the boot path, excluded by §5. The bound stays R0487's [E] (tens to a hundred ns each way). **Second unmade item:** the STOP-step loop's HAL-side cost — under STOP the HAL loop's reads and the 32-step drain run per colour clock (`am_machine.c:406`; 67,611 iterations a frame on the Kickstart screen) and no host or board measurement of the HAL's side exists (the ladder's busy guest averages 5.01 clocks a step, so STOP steps are not all of them there, and not shown to be none; the mean bounds their share only against an assumed non-STOP step length [I]). **Third and fourth unmade items:** the HAL-side cost of the input poll (`kbd_input_poll` at the drain) and of the disk change (`ks_disk_swap`) — the R-PO stage has neither path, and no other capture isolates them. **Fifth:** what the audio ring holds across a long storage stop — the `r0484-bench` capture shows the PWM FIFO never found empty and the drain running through its 157–175 ms stops, not the ring's fill; the R0482 sitting's 333 ms stop carries no drain counter at all | hand-off: owner the SMP Bring-Up release's Gate 4 (exec doc Sec. 21.1, Francesco's trigger), reopening trigger a second core released from the park loop; STOP-loop, input-poll and disk-change costs: owner the first release that instruments the Kickstart loop on the board, trigger any G candidate touching the step cadence or the drain |
| **DTP-8** | **Classification divergence, decided (owner item DISCHARGED by R0492 §2.2, 2026-09-23):** R0490 §3.6 lists "the 64-clock sample cadence" among the AUDIO participant's HISTORICAL constraints (`chipset_temporal_analysis.md:788–790`); R0491 §1 classifies it **Aminds-architectural** on ADR-0046 D2 (`0046:93–96`: K = 64 CCK is a time-domain guarantee chosen by Aminds; the Amiga has no sample clock — the AUDxIR instant and Paula's per-period output are the historical constraints). R0491's reading stands; R0490 is frozen and is not edited | owner: Release F (the graph carries the corrected class); trigger: any later artifact repeating R0490's wording |
| **DTP-2** | The research-release reconciliation (§1) is a governance question for the V0.2 Roadmap | Francesco, at the end |
| **DTP-9** | **Lesson of R0491's review (nineteen attempts, seventeen FAIL):** the headline never moved after attempt 1; sixteen further failures were of three kinds, each preventable before review. (1) **Inventory by re-reading, not by memory:** three HAL crossings were found by reviewers — the wait hook, the status line's reads, the bring-up stages — and two were rows of R0485's own table this release cited; before review, the inventory is diffed row by row against every earlier inventory it cites. (2) **A figure's provenance is a triple** — instrument, run, environment — and a run named from an instrument's description rather than a capture's header is a DTP-5 fabrication (the PMU figure's run was named wrongly three times before the honest answer, "six readings share it", was written). (3) **A repair is not applied until every mirror carries it:** §5 lagged §1 four times, the register rows lagged the analysis three times, the release document's citation list lagged both four times (one entry recorded as corrected at three successive attempts before a grep verified it). Before each review, every sentence changed is grepped for in the analysis, the release document and the state file, and the grep's output is what the log records — never the intention | this track; trigger: any repair recorded in a review log without the grep that proves it landed in every mirror |
| **DTP-6** | **Lesson of R0490's review (eighteen attempts, seventeen FAIL):** a research document earns a PASS only when every figure and every mechanism sentence in it is derivable from a line the instrument PRINTS — not from a probe a reviewer built, not from a sum of rounded cells, not from a recollection of an earlier revision. Concretely: attribution ambiguities are counted and resolved by a printed rule; category totals are printed exact; sub-line events are logged with their clock and kind; an uncertainty is bounded by a printed count, not an argument; and every revision's caption names the instrument revision that produced the captures. Five of the seventeen FAILs were figures that survived from an earlier revision; the sweep before each review must diff the text against the current captures, not read it | this track; trigger: any figure or mechanism claim in a research document without a printed line behind it |
| **DTP-5** | **Lesson of R0487's review (21 blocking findings):** a count is taken from the instrument that records the event (the bus trace), never from a documented figure that is an upper bound; a residual is looked up in the live register before it is "found"; a corpus keeps the provenance its own release corrected it to; a board measurement recorded minutes ago outranks a host projection quoted from an older artifact; and the register's own reviews must re-read the *release document* as well as the artifact after every repair | this track; trigger: any DTP artifact quoting a count without naming the recording instrument |
| **DTP-4** | **Lesson of R0486's review (twelve blocking findings, all mine):** a figure is quoted with its convention (speed vs wall-time), its run and its environment, or not at all; a decomposition claimed as measured must come from ONE run; a source is cited for the rows it carries and no more; and "not on this machine" is checked in the scratch directory before it is written | this track; trigger: any performance figure in a DTP artifact without convention + run + environment |
| **DTP-3** | **Lesson of R0485's review (fourteen blocking findings, all mine):** an inventory is written by reading the source line by line BEFORE review, never from memory of the architecture — slot parity, E period, serial interval, citation lines and "what the loop reads per step" were each wrong once. Every later artifact of this track is read against its citations by the session before the blind reviewer sees it | this track; trigger: any artifact submitted to review without a citation pass recorded in its release document |
