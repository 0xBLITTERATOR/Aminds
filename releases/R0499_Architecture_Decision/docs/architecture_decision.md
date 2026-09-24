# Deterministic Temporal Parallelism — the architecture decision and the final report

**DTP Research Release I (R0499), revision 11 — 2026-09-24** (revision 1
failed its blind review on eight blocking findings: R0491's mandatory
three-way classification inverted, the brief's §8 E read as a class, the
exactness proofs quoted without their conditions, the R0375 stage's speed
quoted where R-PERF1 forbids it in writing, DTP-10's both-ladders duty
unhonoured, five wrong section locators with no citation pass recorded,
the HAL's share attributed to the wrong workload, and Gate C's condition
short by three). Revision 2 failed on seven more, of which the heaviest
was the need limb again: it argued from R-PERF3's polling loop, which is
a DIFFERENT phase of the demo from the one that misses the criterion —
and in that phase the measured decomposition puts the cost squarely where
the candidates' work is. Three of revision 2's own repairs had also
landed in one place and not in their mirrors, and the state file was
never touched at all (DTP-9, a fourth time). Revision 3 failed on one
blocking finding, of the class the track's own DTP-6 exists to prevent:
the deficit window's decomposition was a **pre-R0481** profile that this
repository's own later measurement supersedes (R0485 §6 profiles the
identical frames after R0484), and revision 4 replaced it. Revision 5
applied attempt 4's PASS WITH CONDITIONS — seven repairs in the prose and
the registers, none of them to a figure, a citation or the Gate — and
**attempt 5, a confirming review, returned FAIL on six**: two of attempt
4's own conditions had not reached every mirror (DTP-9, a fifth time),
the brief's exclusions were cited to §5 where they live in §21, a board
reading's t-window was wrong by 5 s, and — the one that was not
bookkeeping — this report's claim that the HAL's cost exceeds either
candidate's expected gain was **backwards for the blitter and an illegal
host-to-board conversion besides**. Revision 6 applies all six and
withdraws that claim. **One of attempt 5's findings did NOT survive
verification and is recorded as refused**, in the citation pass below.
**Attempt 6, also confirming, returned FAIL on three** — the review
history stale in two mirrors, the same forbidden conversion surviving in
§1 in its stronger *sufficiency* form, and a §6.4 citation naming the
wrong row of the right table (R0487 `:242` where the claim lives at
`:244`) — applied as revision 7 with its five conditional and five minor
findings. **Attempt 7, confirming again, returned FAIL on three**, one of
them substantive rather than bookkeeping: R0499-OQ1's two board readings
are of the same **PHASE**, not the same **frames**, and the earlier
wording explained their t-offset by the boots differing when both
captures print an identical `t=5s frame=250 pc=$00000656`. Revision 8
applies it. **Revision 8 then attached a conclusion to that correction —
that the phase also begins ≈ 250 frames earlier and that this corroborates
R0499-OQ1's hypothesis — and attempt 8 refuted it**: the `r0484-bench`
start is not in the record (a partial transcription with no sample
between t = 125 s and t = 185 s), and the premise that the demo's
replayer advances on CPU work is falsified by R0495's own trace, which
puts its row tick on **VERTB, every 4 frames**. Withdrawn in revision 9.
That is the third over-reach of one class in this release, and the class
never varies: **an inference never checked against the source.** Model in
force: Opus 5 (1M context), recorded per Gate Model Policy rule 14; the
Machine Timing design-phase pin is closed and does not apply.

This release makes no measurement of its own. It is a synthesis of the
eight frozen releases A–H and it cites them by line; where a figure is
repeated here it carries the environment and the evidence class the
track's own DTP-1 requires ([D] derived, [M] measured, [E] estimated,
[I] inferred, [C] computed, [H] held open), and the release that measured
it. Nothing new is asserted.

**Reads** — the eight frozen analyses
(`releases/R0485_Temporal_Model_Inventory/docs/temporal_model_inventory.md`,
`releases/R0486_Deferral_Generalisation/docs/adr0054_generalisation.md`,
`releases/R0487_MC68000_Temporal_Analysis/docs/mc68000_temporal_analysis.md`,
`releases/R0490_Chipset_Temporal_Analysis/docs/chipset_temporal_analysis.md`,
`releases/R0491_HAL_Execution_Boundary/docs/hal_execution_boundary.md`,
`releases/R0492_Temporal_Dependency_Graph/docs/temporal_dependency_graph.md`,
`releases/R0493_Parallelism_Candidates/docs/parallelism_candidates.md`,
`releases/R0494_Determinism_Proof/docs/determinism_proof.md`);
Francesco's brief `docs/research/dtp/00_brief.md` §§5–24;
`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` (§1's open questions, §4,
§7, §8's DTP-1…DTP-10 and R0499-OQ1, which this release itself filed there);
`docs/research/oq1_control_2026-09-24.txt` (R0499-OQ1's instrument control,
committed by this release); `PLATFORM_INPUT_MILESTONE_STATE.md` (R-PERF1,
R-PERF2, R-PERF3, R-AUD1, and the two benchmarks at `:219`);
**`docs/research/2026-09-21_performance_evaluation.md`** — whose
**pre-R0481** decomposition revision 3 wrongly quoted (`:40–48`); its own
addendum supersedes it (`:138–150`), and **R0485 §6 carries the
post-R0484 profile of the same frames**
(`temporal_model_inventory.md:264–285`), which is the decomposition this
report uses. It is cited here because the blind Gate 2's second attempt
found this report arguing against it without citing it — not because it
is the only such decomposition in the record, which it is not
(R0490 `:710–716` and `:786–792` carry the same 14.3 and 9.4 host
points);
`releases/R0489_Audio_Status_Window/docs/board_sitting_2026-09-23/step3_stage.txt`
(DTP-10's second ladder); `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md`
Sec. 13 (`:1217–1220`); ADR-0037 D5/C3, ADR-0046 D2, ADR-0048, ADR-0052
A1.1/A2, ADR-0054 D1, ADR-0045 A1; `src/hal/rpi4/boot.S:24–32`; and the
board capture
`releases/R0496_Blitter_Nasty_Unit/docs/board_sitting_2026-09-24/demo_capture_uart.txt`.

**Acceptance and validation.** This report is accepted when (a) every
§22 section is present and answered from a frozen release rather than
from this document's own reasoning, (b) every §23 question is answered
and traceable, (c) every figure carries its source, environment and
class — the tables of §4 and §7 are INDEXES into R0490 §3, R0492 §3 and
R0494 §4 and carry the locator rather than repeating each cell's class,
which is a limit of this report and not of the releases it points at —
and (d) the chosen Gate is justified AND the stronger gates are refused
on the record. It is validated by the blind Gate 2 review in
`docs/gate2_blind_review.md`, whose first attempt found eight blocking
defects in exactly those categories; whose **fourth attempt returned PASS
WITH CONDITIONS on revision 4** — seven repairs to prose and registers,
none touching a figure, a citation or the Gate, applied as **revision
5**; and whose **fifth, a confirming review of that applied revision,
returned FAIL on six** — two of attempt 4's own conditions unlanded in a
mirror, three citation and figure repairs, and **the withdrawal of one
over-claim**, applied as **revision 6**. A sixth finding of attempt 5
was **refused** after verification and the refusal recorded below; and
**attempts 6 and 7, both confirming, returned FAIL on three each**,
applied as revisions 7 and 8. It is validated by all ten reviews and by
the citation pass below.

**Citation pass (DTP-3, DTP-6, DTP-9), revision 11:** every section
locator and every line citation above re-read at its source on
2026-09-24. The pass was first run at revision 2, after the blind review
found five locators that did not carry their claim (R0492 §0's line
range, R0491 §4.3, R0492 §3 vs R0490 §3, R0493 §2.2 vs §2.4, R0486 §3.2
vs §3.1) and one figure attributed to the wrong workload (the HAL's
8.3–9.1 %). **Revisions 3 and 4 added six citations that pass could not
have covered, and all six were re-read at source for this revision:**
`PLATFORM_INPUT_MILESTONE_STATE.md:227`,
`mc68000_temporal_analysis.md:330`,
`temporal_model_inventory.md:264–285`,
`2026-09-21_performance_evaluation.md:138–150`,
`demo_capture_uart.txt:61–67` and `src/hal/rpi4/main.c:195`. DTP-3's
trigger is an artifact submitted to review without a *current* citation
pass recorded — a pass whose recorded date predates the citations it is
claimed to cover fires it just as surely, which is why this block is
re-dated rather than left standing. **Revision 5's own new citations were
read at source before they were written**, not after: the slack map's
seven locators (`0037:491–498` through R0493 `:117`; R0490 `:922` and
`:966` with R0493 `:99` and `:296`; R0493 `:71` and `:181`; R0493
`:79–86` resting on R0487 `:242`; R0490 `:746–749`; R0493 `:443–444`),
the Reads block's four (`2026-09-21_performance_evaluation.md:40–48` and
`:138–150`, R0490 `:710–716` and `:786–792`), `parallelism_candidates.md:95`
in the Release Document, and `PLATFORM_INPUT_MILESTONE_STATE.md:214` and
`:220–221` in the need limb. Two of the slack map's rows changed their
stated source in the process — the ≥ 8 clocks is F-D2's beam race and not
R0490 `:610`, and the presentation's field bounds the FLIP while the
draw's slack is one line — which is why the pass is run before the
review and not in answer to it.

**Revisions 6 and 7 extended the pass again, and attempt 6 was right that
revision 6 had not.** Revision 6 added five citations the revision-4
dating could not cover — `00_brief.md:804`,
`hal_execution_boundary.md:565–575`,
`docs/research/2026-09-21_performance_evaluation.md:25`,
`releases/R0481_Audio_Event_Scheduling/R0481_Audio_Countdown_Fast_Path.md:68`
and `capture3_demo.txt:14–17` — and revision 7 adds
`mc68000_temporal_analysis.md:244` and
`docs/research/oq1_control_2026-09-24.txt`. All seven read at source for
this revision. **`:244` is here because of a defect of this report's
own**: both register rows cited R0487 `:242` for the Workbench boot's
cadence, and `:242` is the DEMO's heaviest-phase row — one grant per
6.11 clocks, the opposite of the point the rows were making. The
Workbench row is `:244`. A wrong locator that happens to sit in the same
table is the hardest kind to catch by reading, and the only defence is
opening it.

**The DTP-9 sweep, recorded because the review log claimed it and the
block did not carry it.** After each repair this revision greps every
mirror for the OLD text, not the new: `"brief's §5"`, `"larger than
either"`, `"would cover the deficit"`, `"on the same guest workload"`,
`"two benchmarks"`, `"Three revisions"`, `":242"` beside `47.6`, `"rev
4"`, `"revision 5"`, `"Four independent reviewers"`, `"frames
9250–10250"` (the frame-anchored trigger), `"corroborating evidence"`,
`"same frames"`, `":242"` beside `47.6`, `"profile of frames 9250"`,
`"revision 9"`, `"Eight reviewers"`, `"EIGHT attempts"`, `"Seven FAIL"`,
`"run-to-run"`, `"single-run spread"`
(narrowed: the bare string `"frames 9250–10250"` occurs legitimately at
`:374`, in `NEXT_BENCH_SITTING.md` and in five frozen releases, so the
blanket rule could not be run as written), and `"corroborat"`. **And the sweep now covers
`tools/` and `docs/research/`, not only the three `.md` mirrors** — that
omission is exactly why revision 8 left the frame-anchored trigger in
the analysis and the wrong `:242` in the committed instrument, both
found by attempt 8. Every hit outside this release's own review log is
treated as an unapplied repair. DTP-9
has now recurred **thirteen** times in this release; the sweep is the only
thing that has ever caught one before a reviewer did.

**Revision 8's own new citations, read at source before they were
written:** `mc68000_temporal_analysis.md:459–464` (six non-historical
rows, counted by opening the class column: one convention, one residual,
**four** architectural — the previous "two further at `:459–460`" was an
exhaustiveness error twice over), R0490 `:51–53`, `:1003` and `:861` (the
Class B verdict and its mass, replacing the label **"R0490 D3"**, which
R0490 does not carry — its D3 is the blitter's flush step), and the two
board captures re-opened line by line for R0499-OQ1:
`capture3_demo.txt:14–17` and `demo_capture_uart.txt:61–65`, plus each
capture's own `t=5s frame=250` boot line, which is what falsified the
"their boots differ" explanation. **That last one is the lesson of this
revision: the claim I had to withdraw was not a citation that failed to
carry its text, but an inference I never checked against the captures at
all.**

**One finding of attempt 5 REFUSED, and the refusal verified rather than
asserted.** The reviewer reported `$4400` as appearing "nowhere in the
repository" and therefore as fabricated under §6.4 — the gravest class of
finding this project recognises. It does appear, twice, and both
occurrences predate this report: `docs/research/2026-09-21_performance_evaluation.md:25`
("15500+, `$4400`, raster wait | 96–97 | 0.965×") and
`R0481_Audio_Countdown_Fast_Path.md:68` ("raster wait, `$4400`"). The
reviewer's repository-wide sweep missed both. **The finding's remedy was
applied anyway, because a real defect sat inside the wrong diagnosis:**
the figure carried no citation and no evidence class, which criterion (c)
requires and DTP-1 makes a trigger. It now carries both. A refused
finding is recorded here rather than dropped, so that a later reader can
check the refusal as readily as the repairs.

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
   (R0492 §0, `temporal_dependency_graph.md:41–44`). Across every row of
   the graph's immediate-causal table the limiting factor is
   **historical**, not Aminds's and not the HAL's, **in every case but
   two** (`:50–53`) — and the two are nameable: the atomic instruction
   handler that collapses the CPU's internal time (Aminds's, and it
   *removes* work rather than adding an edge) and the bring-up stage's
   COLOR00 write, B9 (execution, before any guest runs).
2. **Slack under ADR-0054's WHOLE condition — an observation set sparse
   enough that a whole run may be deferred — exists in exactly one
   participant.** (Other participants have slack of other sizes: the
   blitter a run, audio 64 clocks — §7's map. What none has is Denise's
   observation set.) Its *existence* is historical — any participant whose
   only in-machine observer is as sparse as Denise's CLXDAT would have it
   — but **no other participant has that observation set**: every other
   chip participant has at least one output observed at a one-clock or
   same-clock deadline (R0486 §5, `adr0054_generalisation.md:262–290`;
   R0485 §7). Denise's slack's *size* is an Aminds decision (ADR-0037 D5's
   per-line publication), not a property of the hardware.
3. **Deferral by itself does not pay, and the shipped win did not come
   from it.** R0486 measured deferral alone as a **COST of 1.4 %**
   [M, host, `busy_real`] and 2.3 % [M, host, `busy`]
   (`adr0054_generalisation.md:55`); ADR-0054's measured gain came from
   the quiet-run skip and from
   the fill that a known run extent allowed — work *removed*, not work
   *moved* (R0493 §0, `parallelism_candidates.md:64–70`).
4. **No candidate is both deferrable and independently parallelizable
   as the machine stands.** There is **no Class C candidate — not in the
   machine model and not on the platform** (R0493 §0, `:53–55`). Four
   classifications are **Class D**, each requiring a new architectural
   boundary, representation or publication mechanism; three of them also
   require an **SMP bring-up release that does not exist**, and the
   fourth — Denise beyond the line — is conditional on a *representation*
   rather than on a second core (R0493 `:56–63`, R0492 `:75–77`).

Two of those Class D candidates carry a **proof of exactness**, and the
proofs are not the same shape and neither is unconditional:

- **the blitter's per-slot work across cores** is exact under R0494's
  three invariants I1/I2/I3 — **conditionally on R0490's own same-core
  argument, which R0490 §5 leaves untested under every blit shape**
  (`determinism_proof.md:97–101`; that test is a design release's Gate 4);
- **the presentation worker's** proof is *not* I1–I3 at all: the machine's
  determinism is untouched by construction, because nothing in the machine
  reads what the worker produces, and the proof reduces to **three
  platform properties** — the line copied inside ADR-0037 C3's 64 µs
  lifetime, the flip presenting only a fully cleaned half, the ring kept
  inside its slack (`determinism_proof.md:126–133`).

Exactness, so conditioned, is not the obstacle. **Economics is**, and it
is unresolved in a way no document in this track can resolve:

- the blitter's cross-core form is expected to move ≈ 9–10 % of the heavy
  phase's host work [I, host] — the per-slot symbols are **11.3–11.6 of the
  blitter's 14.3 host points** [M, host] (`parallelism_candidates.md:178`)
  — and, in its **worst case, to LOSE 1–2 HOST points** [E]
  (`parallelism_candidates.md:95`; host points, not the board ladder's
  capacity points — brief §19 forbids the conversion) against today's
  single core (R0493 §2.1);
- the presentation worker meets ADR-0048's **measured regression** head on
  (+fb 115 against 117/118 [M, board, ADR-0048's Gate 5 readings of
  2026-09-07], `0048:19–25`);
- and **three of the quantities the decision needs have never been
  measured**: the cross-core join (R0487 5.3's [E] — tens to a hundred
  nanoseconds *each way*, **a round trip of 40–200 ns**; R0493 `:89–91`
  prices each transfer as a full round trip, which is the convention this
  report uses — DTP-7), the worker's wake-up from `wfe` (no figure in the
  record at all), and the late fraction — how often Core 0 would have to
  compute anyway (R0494 §4).

**And the need, stated honestly, does not point at multicore.** Two
things, in this order, because the first is easy to get wrong.

**There IS a live criterion the machine currently misses — one of the
two, and precisely which one matters.** Francesco set them: *"il nostro
benchmark è il 100% fisso sulla demo e il 100% fisso dopo la scrittura su
disco"* — the two benchmarks of 2026-09-21
(`PLATFORM_INPUT_MILESTONE_STATE.md:219`; verbatim at
`docs/research/2026-09-21_performance_evaluation.md:6–7`). Of the two,
**benchmark 1 is missed and benchmark 2 is met**: benchmark 2 holds after
the write and dips only *during* the first commits — *"benchmark 2 holds
AFTER the write and dips DURING it"*, and from the second commit on
`ratio=100` at every status line through 16 commits
(`PLATFORM_INPUT_MILESTONE_STATE.md:220–221`) [M, board]. Benchmark 1 is
the one the machine misses: the demo's heaviest phase
reads `ratio` **99 / 95 / 95 / 95** across t = 180–195 s with
`bplcon0=$2000`, then **98** at t = 200 as the phase changes to `$6400`,
and **118** / **105** at t = 205–210 (the 2026-09-24 capture on
`r0496-bench` [M, board],
`releases/R0496_Blitter_Nasty_Unit/docs/board_sitting_2026-09-24/demo_capture_uart.txt:61–67`).

**Two board readings of the same PHASE disagree, and this report does not
resolve it.** On `r0484-bench`, 2026-09-22, the same phase read **100 /
98 / 98 / 98** [M, board] (`PLATFORM_INPUT_MILESTONE_STATE.md:227`), and
**R0487 §6 states benchmark 1's remaining margin as 2 %** on that basis
(`mc68000_temporal_analysis.md:329–330`) — a frozen release of this track.
The 2026-09-24 reading is taken as current (DTP-5: the later capture, on
the later image), which makes the margin ≈ 5 % and **supersedes R0487's
2 % wherever this report relies on it**. The three-point movement between
the two images is **unexplained and is recorded as an open item**:
**R0499-OQ1**, owner Custom Chipset. A hypothesis worth testing first,
recorded as a hypothesis and not a finding: R0496 changed the blitter's
nasty-off yield so the 68000 obtains a slot every ≈ 5 colour clocks [D — ADR-0036 A2 **states it**:
`docs/adr/0036-blitter.md:1574`, "one access per 5 colour clocks at
either request phase", **derived** at `:1575–1578` (three unsatisfied
clocks plus ADR-0015 D4's two-clock access, parity-independent) and
**cross-checked there against a V2 trace of 1,454 CCK over 275 bus
cycles, 5.3**; restated at `:1679`. The **8** is the pre-A2 rendering,
`releases/R0495_Demo_Audio_Gaps/R0495_Demo_Audio_Gaps.md:20`.
*Revision 9 wrote "NOT derivable from A2 as printed … carried as
inferred, never as derived" and cited `PLATFORM_INPUT_MILESTONE_STATE.md:231`,
which is R-AUD1 and not this item. Both halves were wrong, and they were
written by applying a review finding WITHOUT OPENING THE ADR IT WAS
ABOUT — against this release's own rule that every finding is verified
at source before it is applied. The two register rows had it right all
along and were left alone; the analysis was "corrected" into an error.*]
instead of every 8 against a busy blit, which makes the guest execute
more instructions per frame in exactly this blit-heavy phase — host time
the model must pay. Trigger: a host profile of **the `bplcon0=$2000` PHASE** before and
after `b4145f57` — **phase-anchored, never frame-anchored**: the phase
sits at different frame numbers in the two runs, so profiling "frames
9250–10250" on both sides would compare DIFFERENT demo content. It costs
no board sitting, and it requires **N ≥ 5 passes per build with the mean
and spread reported per window**, because the instrument's own control
measured a **4.97-point difference between one pass of each build** against
a ≈ 3-point board movement (no same-build repeat was taken); a difference inside that spread is no result. **Not "at identical
guest workload", the rule's usual basis: that is unattainable here, and
the unattainability IS the hypothesis** — the change alters how many bus
slots the 68000 gets, so the guest genuinely diverges (the control run
shows a different `pc` at the same frame, not merely a different speed).
The comparison is made at **identical AMIGA time**, which
`tools/research/oq1_grant_cadence.sh` gives by construction — every
window is 250 frames = 5 s of Amiga time whatever the guest did inside
it — with **`host_ms` as the measure**, because that is what the board's
`ratio` is made of, and **`steps` as the explanatory variable**. *(This report does not quote the R0375
stage's 3.2–3.3×: R-PERF1 forbids it in writing — "Do NOT quote 3.19x as
the machine's speed — it is one stage's micro-workload", owner Francesco
— and it would make the need look settled when it is not.)* The 118 is
not the deficit being repaid, either: it is the governor's unbounded
catch-up, which **R-PERF2 records as a defect** — *"a real Amiga never
does this"* — with ADR-0052 Amendment A2 proposed and unratified, owner
Francesco.

**And the margin is thin everywhere, which is a different statement from
a miss.** The full Kickstart workload with both sinks attached runs
unpaced at **1.15× to 1.26×** [M, board, R-PERF1, 2026-09-21 — **pre-R0483**,
as R0491 `:567` dates the reciprocal; no later unpaced reading of this
workload exists, so nothing supersedes it, but it is not the machine
today]. That is headroom
*above* real time, not a deficit: R-PERF1's own trigger sets the unpaced
bar at 115 and records the minimum as "EXACTLY the RTF-3 criterion …
with zero margin" (`PLATFORM_INPUT_MILESTONE_STATE.md:214`). This report
quotes it as the thinness of the margin the benchmarks sit on, never as
evidence that the criterion is missed — benchmark 1's `ratio` readings
are that evidence, and they are the paragraph above.

**Where that deficit's time actually goes.** The window is frames
9250–10250, `bplcon0=$2000`, and this track's own **Release A** profiled
exactly those frames after R0484 — four merged passes, 1,432 samples
(`temporal_model_inventory.md:264–285`) [M, host, post-R0484]. **It is the
latest host profile of these frames and it predates R0496, R0497 and
R0498** — no later one exists anywhere in `releases/` or `docs/`, so
DTP-6 is satisfied; the disclosure is made because **R0499-OQ1 is
precisely the claim that R0496 moved this window**, and because §5 makes
the equivalent disclosure for the `$4400` phase:

| subsystem, frames 9250–10250 | share of sampled host time |
|---|---|
| **Denise** | **27.3 %** |
| **blitter** | **14.3 %** |
| bitplane DMA | 11.2 % |
| the 68000 side (an upper bound — the group includes accessors the DMA engines also call) | ≤ 10.5 % |
| **Paula audio** (four live channels) | **9.4 %** |
| `am_chipset_tick` + `derive_ipl` | 8.8 % |
| `enter_one_cck` + timing | 7.4 % |
| disk (drive idle) | 4.1 % |
| Copper, sprite DMA, serial, CIA, everything else | 6.9 % [C — this report's own sum of four cells R0485 prints separately: 2.0 + 1.1 + 1.6 + 2.2 at `temporal_model_inventory.md:281–285`; DTP-4 forbids passing a sum of rounded cells off as measured] |

*(Two earlier revisions argued this limb wrongly, and the blind Gate 2
caught both. Revision 2 argued from **R-PERF3's** polling loop, whose
window is t = 315–500 s — the `$4400` raster-wait phase at `ratio`
**96–97** [M, board] — and not this one. Both the `bplcon0` value and the
ratio are the 2026-09-21 evaluation's row for frames 15500+
(`docs/research/2026-09-21_performance_evaluation.md:25`: "15500+,
`$4400`, raster wait | 96–97 | 0.965×"). **That 96–97 is the phase's
PRE-R0481 measured reading**, and R0481 `:68` projects the same phase to
**~1.16×** — a projection, not a measurement, and no later board capture
reaches that window (`r0496-bench` ends at t = 235 s), so this is not a
DTP-6 supersession; it is the class DTP-6 guards, named here rather than
left silent. R0481 names the same phase
(`releases/R0481_Audio_Event_Scheduling/R0481_Audio_Countdown_Fast_Path.md:68` —
note the directory name differs from the file's); at 50 frames a second, frame
15500 is t = 310 s, which is that window. Revision 3 then quoted the **pre-R0481** table from
`docs/research/2026-09-21_performance_evaluation.md:40–48`, which that
same document supersedes in its own addendum (`:138–150`: after R0481,
Paula falls to ≈ 4 %) and which R0485 §6 replaces for these exact frames.
The giveaway was internal: this report bounds audio's deferrable mass at
"under 4.7 host points", which is half of **9.4**, not of 24. Brief §20
forbids exactly this — do not quote an older figure when the repository
holds a later frozen measurement — and DTP-6 exists for it.)*

**So the deficit lies where the candidates' work is — a **structural**
bridge from a board deficit to a host profile, not the numeric conversion
§19 forbids, and licensed [I] by `mc68000_temporal_analysis.md:327–329`
("the host→board proxy is ~5.2 … the share is expected to transfer
approximately [I] — not exactly") and by
`PLATFORM_INPUT_MILESTONE_STATE.md:219` ("a valid RELATIVE proxy, checked
rather than assumed"), and Gate C is refused
on economics rather than on the absence of a target — and the corrected
profile refuses it more cleanly than the wrong one did:**

- the **largest** term is **Denise, 27.3 %**, which ADR-0054 and R0484
  already attacked **same-core**; its cross-core form is "Denise beyond
  the line", which R0493 classes a **representation question and does not
  recommend**;
- the **second**, the **blitter at 14.3 %**, is the best-supported
  candidate — its per-slot symbols are 11.3–11.6 of those points and its
  expected case is the largest of any candidate's, **≈ 9–10 % of the
  heavy phase's HOST work** [I, host]. *This report previously added that
  the expected case "would cover the deficit"; that is withdrawn too.*
  The deficit is benchmark 1's **board** `ratio` shortfall of ≈ 5 %
  [M, board], and setting a host-side gain against it is the conversion
  **brief §19 forbids by name** — the same error §6 withdraws in its
  weaker form, left standing here in its stronger one, a sufficiency
  claim. And its **worst case is a loss** against a join nobody has
  measured;
- **bitplane DMA (11.2 %)** and **the 68000 side (≤ 10.5 %)** are
  **Class A** and immovable;
- **audio (9.4 %)** is third among the candidates and R0493 ranks it
  **last**, its deferrable mass bounded only from above — under 4.7 host
  points [I] — because its mix has never been executed in a profiled run
  (`run_guest_perf.c` attaches no sink,
  `parallelism_candidates.md:103–112`).

The reason not to take Gate C is therefore precisely §12's: it would be
choosing an architecture on an estimate.

**The decision this research RECOMMENDS is Gate B** (§12) — for
Francesco's approval, not settled here — with Gate C named as reachable
on a stated and measurable condition rather than rejected.

---

## 2. S2′ interpretation — which properties of ADR-0054 are general

R0486 separates four things the shipped Denise work had fused
(`adr0054_generalisation.md` §3):

| property | general or specific | evidence |
|---|---|---|
| **Temporal ownership** — a participant owns its state between two observations of it | **general**: it is a statement about the observation set, and every participant has one (R0485 §7 enumerates all seventeen) | R0486 §3.1 |
| **The observation set is what bounds the ownership** | **general**, and it is the analytic instrument this whole track ran on | R0486 §3.1, property P2 (`adr0054_generalisation.md:104–107`) — §3.2 is the properties SPECIFIC to Denise |
| **Deferral of the owned work to the observation** | **general in kind, negative in value on one core**: a cost of 1.4 % (`busy_real`) / 2.3 % (`busy`) [M, host], measured | R0486 §2 |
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
  6 skip, 2 reorder, 2 event), **plus three more outside the model that
  also decouple**, and **all are same-core**; ADR-0054 D1 is the only
  precedent that defers a participant's *work* (R0485 E4, `:515–521`).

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
E cycle at 5. Every one of those distances is **historical** (R0492 §2.1) — with §2.5's
four carve-outs noted in §7. R0487 §8 `:459–464` carries **six**
non-historical entries on the CPU side — an Aminds convention, the Aminds
residual DS-2, and four Aminds-architectural; **none** is about a temporal
distance. The table then continues with two more non-historical rows —
`:465`, the Amdahl ceiling, "a measured bound, host", explicitly outside
the classification, and `:466`, the cross-core round trip, **execution** —
and neither is a temporal distance *inside the machine* either. *(This
sentence has been corrected three times for exhaustiveness: "two further
at `:459–460`", then "four at `:459–462`", now six plus two. An
exhaustive claim about a table is worth making only by counting the
table's own class column, which is how it was finally settled.)*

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
| CIA, disk, serial | the machine, per E cycle / per word | the E cycle (5 clocks); the disk's DSKSYN/DSKBLK at one clock | coarse input, one-clock deadlines | coarse but dense in effect | no | **B, declined on mass** (R0490 §0 `:51–53` and §5 `:1003`, the mass at `:861`; R0492 `:56–58` — **not "R0490 D3"**, a label R0490 does not carry: its D3 is the blitter's flush step) |
| Presentation (platform) | the HAL, per line and per field | the framebuffer flip | a field | yes | **D**, exactness proved (H) | **D** |

Sources, corrected at the blind Gate 2: the **per-participant fields** are
**R0490 §3** (`chipset_temporal_analysis.md:354`, `:367–375`), which
R0492 `:281–284` names; R0492 §3 (`:273–315`) carries four columns —
Denise, the blitter, audio, and the CPU as control. The
**classification** is R0493 **§0 and §2.1–2.5** (`:140` is the cost
model, not the classification). The proofs are R0494 §2.1 (the blitter)
and §2.2 (the presentation worker). **No row is Class C.**

Five of the brief's eleven matrix columns — inputs, outputs, dependency
density, synchronisation requirement, worst-case risk — are **not
reproduced here**: they are carried per participant in R0490 §3 at the
lines above, and this report points at them rather than copying ninety
cells it did not derive. Six participants the brief's §7 lists are not
rows above and live in R0490 §3 and R0492 §2.1: the memory system, the
bus and arbitration, interrupts, **Agnus** (the beam counters, the DMA
grid and arbitration — R0490 §3.1, R0485 §7.3), input, and the register
paths. (The serial port IS in the table, in row 7 with the CIAs and the
disk.)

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
- **Aminds architectural constraints**, taken from R0491 §5's own
  classification (`hal_execution_boundary.md:742–749`): **the line**
  (Aminds-architectural and model-side); **the field wrap and the
  64-colour-clock sample** (Aminds-architectural, sink-gated —
  `am_bus.c:176`, `:220` (R0491's pre-R0498 line numbering)); **the field** (Aminds-architectural for the
  flip — a Platform Output convention — for input, and for the
  write-through's cadence). Plus the per-line publication that sizes
  Denise's window (ADR-0037 D5) and the atomic instruction handler.
  On the sample cadence note the track's own **DTP-8**: R0490 §3.6 had
  called it historical, R0491 corrected it to Aminds-architectural, and
  R0492 carries the correction. Since R0498 that same cadence is **also
  the machine's audio output-stage clock** (ADR-0045 A1.D1) — a coupling
  created after this track's measurements, recorded here because a later
  reader must know the constant is no longer Platform Output's alone —
  **and that the machine-side stage is no longer sink-gated**: since
  R0498 the mix and the filter run on that cadence whether or not a sink
  is attached, and only the sink CALL is behind the NULL guard
  (`am_bus.c:235`, `:254`; ADR-0045 `:264–275`). R0491's "sink-gated" is
  its frozen wording and is not edited.
- **HAL / execution constraints**, same source: **the drain, the
  throttle-wait producer, the wait hook, the step, the status line, the
  stops' duration and the bring-up stages**. **None of them bounds a
  machine-side ownership**; they are where the machine's three coarse
  exits meet the platform, and their cost is a bill rather than a
  boundary.
- **ARM64 / Raspberry Pi 4 execution constraints** — the brief's fourth
  class, and the one this report can say least about because no second
  core has ever run. R0491 §4.4 (`hal_execution_boundary.md:663–738`)
  carries them: one `am_machine_t` of 1,333,048 bytes (**1,333,128** since R0498 —
  `src/hal/rpi4/main.c:195`'s static assertion), per-core L1, a shared L2 and DRAM, and the GPU and the DMA
  engines as further agents on that same DRAM — so a second core's working
  set and a worker's hand-off buffers would contend for L2 and memory
  bandwidth with the framebuffer's own traffic. **None of it is
  measured**, and the precondition beneath it — whether the A72 cores
  participate in cluster coherency once Aminds takes control — is
  registered as **unestablished** in
  `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` Sec. 13 (`:1217–1220`).

**Opportunities the HAL preserves:** all of them. **Opportunities lost to
execution-boundary cost:** the reciprocal transfer — the draw, the audio
and the pacing are **≈ 8.3–9.1 % of the REAL WORKLOAD's speed and ≈ 33–41 %
of its headroom above real time** [I, by the reciprocal across R-PERF1's
115–126 with-HAL board range], **derived from the busy guest's measured
12 of 135** [M, board] — whose own figures are 8.9 % and 34 %
(`hal_execution_boundary.md:137–146`, §3.8 `:565`). It is a **lower
bound**, on the board, on what the HAL costs. **This report previously
added that it is "larger than either Class D candidate's expected gain";
that claim is withdrawn, and it was wrong twice over.** Read as
percentages it is backwards for the blitter — the HAL's 8.3–9.1 % [I,
board] against an expected ≈ 9–10 % [I, host] — and read as points it is
the host-to-board conversion **brief §19 forbids by name**, which this
same report flags twice (`:176–178`). Neither candidate's expected gain
has ever been expressed in the HAL's environment, workload or
denominator, so **the two are not comparable**; R0491 makes no such
comparison and `hal_execution_boundary.md:565–575` carries the
lower-bound statement alone. The inference was this report's own, and it
was the one place it over-claimed.

**Both ladders, as DTP-10 obliges this release** (owner: Release I, quotes
both): R0467's capture of 2026-09-17, which R0491, R0492 and R0493 cost
with — none 135 ×4, +hook 135, +fb 129, +fb+audio 126, capacity 123,
paced 100 [M, board, R0467's after-capture, 2026-09-17], i.e. the
platform's parts 6 / 3 / 3 = **12 of 135, 8.9 %**; and
Francesco's of 2026-09-23 (`releases/R0489_Audio_Status_Window/docs/board_sitting_2026-09-23/step3_stage.txt`, image `r0490-stage`) — none
146, +hook 146, +fb 139, +fb+audio 135, capacity 132, paced 100
[M, board, `r0490-stage`, 2026-09-23], i.e. 7 / 4 / 3 = **14 of 146,
9.6 %** (R0481 and R0484 landed between them).
**Every verdict in this report stands on either: the shares moved by less
than one point.**

**The two boundaries R0491 answers the brief's §8 E with** — §8 E is the
brief's subsection on HAL abstraction cost, not a class — are the
**keyboard's per-field visibility (Aminds-architectural, R0491 §3.5)** and
the **sinks' work inside the colour clock (execution, §3.8)**
(`hal_execution_boundary.md:182–184`). Neither admits a parallel domain.

---

## 7. Dependency graph, slack map, synchronisation budget

**Graph** — R0492 in full, and its five edge categories with their
limiting factors: **immediate causal** (the grant, distance zero one way
and one clock the other; the register paths, zero and same-clock; the IPL,
the next instruction boundary; the Copper's writes, zero to one clock; the
sprites' words, the clock; the beam race, 8 clocks measured minimum; the
CIAs' E cycle, 5 clocks) — **historical in every row but two**, and the
two are the atomic instruction handler (Aminds, and it removes work) and
the bring-up stage's COLOR00 write, B9 (execution, before any guest runs)
(`temporal_dependency_graph.md:41–53`); **deferrable with sparse
observers** (three); **deferrable with coarse observers** (three: the
CIAs' E cycle, input to the field, the drive to the card); **conditional**
(four); and **historical-by-construction** (the rest). **No machine edge
is parallelizable today**, for a reason that is not about the Amiga at
all: *one core is released* and *the join is unmeasured* (R0492 §0).
R0492 **§2.5** carries four notes classed otherwise than §2.1's
distances — the register file as one structure and the IPL's two
derivation points (architectural), and the sprites' and bitplane's
parallelizability verdicts (execution)
(`temporal_dependency_graph.md:262–267`; summarised at `:83–87`).

**Slack map** — where useful slack exists. It is an INDEX, per criterion
(c), and each row's locator, re-read at source for revision 5: **Denise's
64 µs** is ADR-0037's lifetime contract C3 read by R0493 `:117`
(`0037:491–498`); the **blitter's ≥ 8 clocks** is F-D2's measured beam
race, ≈ 2.26 µs (R0490 `:922`, `:966`; R0493 `:99`, `:296`); its **≈ 382
clocks ≈ 108 µs** is R0493's derivation from ≈ 28.7 busy steps × 13.32
CCK (`:71`, derived at `:181`) [D]; the **≈ 1.7 µs worst case after
BLTSIZE** is R0493 `:79–86`, **mean-derived from R0487 `:242`'s one grant
per 6.11 clocks and explicitly not a floor** — that release states the
record holds no minimum inter-grant distance, so the true worst case is
shorter and unrecorded; **audio's 64 clocks** is R0490 `:746–749`; and
the **presentation's field** bounds the FLIP, not the draw, whose slack
is one line (R0493 `:443–444`):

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
| the blitter's D form | ≈ 99 a frame on the heavy phase, plus re-snapshots | one per flush clock over eight items — **item 3 ≤ 195, item 4 = 99**; item 1's D-range reads: on heavy none inside a pending run, on Kickstart boot 14 in 1,000 frames within a line, 2.8 a frame within ten lines, 49 within a frame (unresolved) (R0494 `:524`) | **none** — Core 0 computes when the worker is late | none | the snapshot buffer, the result buffer, one "delivered up to word N" counter | the per-join cost, the `wfe` wake-up, **item 2's rate** (its instrument is specified in R0494 §3.4 and was never built), the late fraction |
| the presentation worker | one queue slot per window line (256 of 312), one flag per field | **none on the machine's side** — Core 0 reads the flag at the field boundary | none; a late worker **drops a field** rather than falling back to Core 0 | none | the line queue (N × 3.6 KB), the per-half flag, **the ring** (R0494 `:525`) | the drop rate, and **the net Core 0 saving after the queue copy** — ADR-0048's regression is the measured bar it must clear |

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
open bounds. Expected ≈ 9–10 % of the heavy phase [I, host]; the ≈ 11 host points are the
figure R0493 `:92–93` qualifies as "before the landing"; **worst case a
1–2 HOST point loss** [E] (`parallelism_candidates.md:95`).

**(2) The presentation worker on a second core** (R0493 **§2.4**, R0494 §2.2).
Core 0 publishes each Display Representation line at `hpos == 0` and
copies it into a queue slot within ADR-0037 C3's 64 µs lifetime; Core 1
drains into the framebuffer's back half, cleans it and marks the half;
**Core 0 posts the flip**. B4's audio segment producer moves to Core 1
with it — which is why the ring appears in the shared state above (R0494
`:385–389`); the sample tap itself stays Core 0's. Conditions: the SMP
release; a line queue that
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
   costs 1.4 % on the host [M, host] (R0486 §2). The shipped Denise gain was the
   skip and the fill.
2. **"Denise's slack generalises to the other chips."** Falsified by
   enumeration: every other chip participant has an output observed at a
   one-clock or same-clock deadline (R0485 §7, R0486 §5).
3. **"The blitter is the obvious second core."** Survives exactness
   (R0494) and fails economics: the same-core form has no proven gain,
   and the cross-core form's worst case is a loss (R0493 §2.1).
4. **"The HAL is what is holding the machine back."** Falsified: the HAL
   preserves every ownership and limits none (R0491). Its cost is real
   (≈ 8.3–9.1 % of the real workload's speed [I, board]) but it is not a
   *boundary* — it is a bill.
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
10. **Minimum synchronisation architecture?** They differ. **The
    blitter's:** a snapshot buffer, a result buffer and one progress
    counter; no locks, no waits — **Core 0 computes when the worker is
    late**. **The presentation worker's:** the line queue, the per-half
    flag and the ring; no locks, no waits — and a late worker **drops a
    field** (R0494 `:524–525`).
11. **Worst-case synchronisation cost?** **Unmeasured** — the estimate is
    **40–200 ns per ROUND TRIP** [E] (R0487 `:281–283`: "tens to a hundred
    nanoseconds each way"), with ≈ 99 hand-offs a frame **priced as full
    round trips** by R0493's convention — **each hand-off's TWO transfers
    priced as a full round trip** (`:89–91`: 99 round trips at 40–200 ns
    are ≈ 0.02–0.1 % of the frame, "carried below as ≈ 0.04–0.2 %, each
    transfer priced as a full round trip") — ≈ 0.04–0.2 % of a
    frame; the `wfe` wake-up has no figure at
    all; the late fraction is unknown. This is the honest answer and it is
    why Gate C is not taken.
12. **Maximum useful deterministic parallelism on the Pi 4?** Bounded
    above by the two Class D candidates: the blitter's per-slot symbols,
    **11.3–11.6 of its 14.3 host points** on the heavy phase [M, host]
    (`parallelism_candidates.md:178`), and the presentation's **6** — the
    draw, `+fb` 129 against `+hook` 135 [M, board] — **plus an
    undecomposed part of the audio's 3**: the tap stays on Core 0 and only
    B4's producer moves (R0494 `:385–389`), and R0491 `:751–752` does not
    decompose that 3. R0493's figure for the whole platform presentation
    work is **12 of 135** (`parallelism_candidates.md:113–115`) — **R0467's
    2026-09-17 ladder; DTP-10's trigger fires on any figure derived from
    the 12-of-135 split, so read it with §6, which quotes BOTH ladders
    (the 2026-09-23 `step3_stage.txt` gives 7 / 4 / 3 = 14 of 146, 9.6 %,
    against this 6 / 3 / 3 = 12 of 135, 8.9 %) and finds the shares moved
    by under a point.** **Neither is realisable without the SMP release**, and
    neither is justified by a need that exists.
13. **Is it large enough to justify the complexity?** **No, today** — but
    not because there is no target. The deficit is ≈ 5 % across one
    ≈ 20 s phase of the demo, against Francesco's own criterion — a
    **board** `ratio` shortfall [M, board]; the candidates' expected case
    is single-digit **host** work [I, host] and their worst case is
    negative. **The two are named in their own environments on purpose:
    brief §19 forbids setting one against the other, so "is it large
    enough" is answered on each side separately and never by subtraction;** and **five of the seven deciding quantities need a core that
    has never executed Aminds code** (`boot.S:24–32`).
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

## 12. THE DECISION THIS RESEARCH RECOMMENDS — Gate B

*(For Francesco's approval. Manifest §6.3 and the brief's §1 keep final
architectural authority and release approval with him; his own covering
instruction for this track was that the V0.2 Roadmap is defined together
at its end. Nothing below is settled by this document.)*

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
economically* justified. Architecturally, two are — H proved them exact, the blitter's
conditionally on R0490's untested same-core argument and the presentation
worker's on three platform properties rather than on I1–I3.
Economically, none is, and the gap is nameable rather than vague:

| what is missing | needs a released core? | who can supply it |
|---|---|---|
| the cross-core join's real cost on this A72 | **yes** | the **SMP Bring-Up release** — a `src/` change to `boot.S`'s park loop, excluded from this track by the brief's **§21** (`00_brief.md:804`) — the track's own §5 restates those exclusions, and this report cited the restatement's number against the brief |
| the worker's wake-up from `wfe` | **yes** | the same release |
| the late fraction — how often Core 0 computes anyway | **yes** | the same release |
| the presentation worker's **drop rate** | **yes** | the same release |
| whether the A72 cores participate in cluster coherency when Aminds takes control | **yes** | `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` Sec. 13, which registers it as unestablished (`:1217–1220`) |
| **item 2's rate** — how often a foreign write lands in a pending D range | **no** | a host instrument **specified in R0494 §3.4 and never built**; this track could have made it and did not |
| the presentation worker's **net Core 0 saving after the queue copy** | **no** | a host measurement against ADR-0048's regression, which is the bar it must clear |

Seven, not four: R0494 §5 hands the last two to this release directly, and
they are the two that do **not** need a second core — which makes them the
cheapest first step if Francesco wants the question reopened.

**The research would recommend re-opening Gate C** once those quantities
are measured and the blitter's cross-core form shows a gain rather than a
loss. Until then, choosing Gate C would be choosing an architecture on an
estimate — and whether to spend a release finding out is Francesco's call,
not this document's.

**Why Gate D was rejected.** Gate D needs *multiple sufficiently
independent temporal domains*. The graph has one centre and three
sparse-observer edges, one of which is already exploited same-core, one
of which is a representation question, and one of which (audio) ranks
last and has never been profiled with a sink attached. There is no second
domain, let alone several.

---

## 13. What this release hands to the V0.2 Roadmap

Three things, and none of them is a `src/` change:

1. **The decision above**, with Gate C's **seven** measurements named as
   the condition — two of which need no second core — which makes "an SMP
   bring-up release" a *research-driven* proposal with a stated payoff
   test, not an ambition.
2. **The instrument**: temporal-ownership analysis, the graph, and the
   invariants I1–I3, which apply to any future candidate — including ones
   this track never saw, because the Roadmap may change what the machine
   does (ECS, AGA and a faster CPU are all out of scope today, and all
   would change the slack map).
3. **Three questions for the V0.2 session, all Francesco's**, which the
   state file has been collecting as the track ran (§1 there):
   1. **How the Roadmap should name research releases** (DTP-2). They
      produced documents, not code. Roadmap §6 *does* define Research, and
      R0455 is a precedent for reconciling one — so this is a naming and
      placement question, not a void.
   2. **Where this milestone sits relative to Historical Validation.**
   3. **What *"1.0× fixed on real software"* becomes as a Roadmap
      criterion** — the benchmark he set on 2026-09-21, and *"il 100%
      fisso sulla demo"*. This one bears on §1 of this very report: **at
      `ratio` 95 the demo's heavy phase misses it today.** Whether that
      makes the SMP question live is his to decide, and §12 gives the
      cheapest two measurements that would inform it.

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
- **That the exactness proofs are unconditional.** The blitter's rests on
  R0490's same-core argument, which is untested under every blit shape;
  the presentation worker's is three platform clauses, not I1–I3 (§1).
- **Item 2's rate** and **the presentation worker's net Core 0 saving**:
  both measurable on the host, both unmeasured, both handed to this
  release by R0494 §5 and left open by it (§12).
- **Audio's deferrable mass**, which is bounded only ABOVE — under 4.7
  host points [I] — because its mix has never been executed in a profiled
  run: `run_guest_perf.c` attaches no sink (R0493 `:103–112`).
- **Anything measured for this release.** No figure anywhere in this
  report is new; every one is quoted from a frozen release, with its
  environment and class.
