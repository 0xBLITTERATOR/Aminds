# R0499 — blind Gate 2 of DTP Research Release I

## Attempt 1 — revision 1 (2026-09-24, blind Opus 5) — FAIL

**The reviewer reached Gate B independently on the same record** and
argued each of the other three gates down from the frozen releases. The
FAIL is the document that carries the decision, not the decision: eight
blocking findings, every one verified at source by the session before it
was applied.

| # | finding | the session's own verification | applied in revision 2 |
|---|---|---|---|
| B-1 | §6 **inverted R0491's mandatory three-way classification** — three of the four cadences it called "execution" (the line, the 64-clock sample, the field) are **Aminds-architectural** in the frozen release, and three execution boundaries were dropped; the 64-clock cadence was classed both ways six lines apart | `hal_execution_boundary.md:742–749` read: the classification is exactly as the reviewer states | §6's two bullets rewritten from that passage |
| B-2 | "two boundaries R0491 classed E" reads the brief's **§8 E** (HAL abstraction cost) as a class, and reclassifies the keyboard boundary | `hal_execution_boundary.md:182–184`: the keyboard's per-field visibility is **Aminds-architectural** (§3.5), the sinks' work inside the clock **execution** (§3.8) | restated |
| B-3 | the exactness proofs quoted without their conditions, and I1–I3 applied to a candidate they do not govern | `determinism_proof.md:97–101` (the chain is CONDITIONAL on R0490's untested same-core argument) and `:126–133` (the presentation worker's proof is three platform properties) | both stated in §1, §8, §12 and the release document |
| B-4 | **3.32× quoted as the machine's speed**, which R-PERF1 forbids in writing, as the load-bearing premise of "the machine does not need it" | `PLATFORM_INPUT_MILESTONE_STATE.md` R-PERF1: *"Do NOT quote 3.19x as the machine's speed — it is one stage's micro-workload"*, owner Francesco | the limb **rewritten**: the real workload is 1.15–1.26× [M, board], the demo misses Francesco's own criterion, and the reason multicore does not close it is **R-PERF3** — the demo's time goes into a tight register-polling loop neither candidate touches |
| B-5 | **DTP-10 names Release I by name** as the owner that quotes both ladders; revision 1 quoted one | `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:135` | both ladders quoted in §6 with the state file's own note that every verdict stands |
| B-6 | five section locators do not carry their claim, and no citation pass was recorded | each checked at source | all five corrected; a citation pass and an acceptance/validation block added |
| B-7 | the HAL's 8.3–9.1 % / 33–41 % attributed to the busy guest; it is the **real workload's**, [I] by the reciprocal, derived from the busy guest's measured 12 of 135 | `hal_execution_boundary.md:137–146` | restated with convention, run and environment (DTP-4) |
| B-8 | Gate C's condition short: R0494 §5 hands this release two more — **item 2's rate** and **the net Core 0 saving** — and they are the two that need no second core | `determinism_proof.md:582–587` | the table is now seven, with a "needs a released core?" column |
| C-1…C-10 | evidence classes missing on eight figures; Q10 wrong for the presentation worker; the matrix missing five columns and six participants; the 118 sprint called a repayment where R-PERF2 calls it a **defect**; the verdict **legislated** rather than recommended; DTP-2 handed as the only open item where the state file records three; §14 incomplete; no evidence-sources block; 40–200 ns is a round trip; the joins column dropped R0494's counts | each read at source | all applied |
| M-1…M-9 | the ratio window, the thirteen mechanisms' "plus three", the slack qualifier, Denise's condition, "before the landing", the CIA/disk/serial class (**B, declined on mass**, not A), the ring in the shared state, the dependency-graph section's thinness and its two unnamed non-historical rows, §2.5's carve-outs | read | all applied |

**Two arguments the reviewer made that improved the report rather than
corrected it**, and both are adopted:

1. *"The report should stop leaning on 'the machine does not need it'."*
   Stated honestly the need argument **inverts** — there is a live,
   owner-set criterion the machine misses — and Gate B survives for a
   better reason: R-PERF3 says the demo's dominant cost is chipset
   register reads in a tight CPU poll loop, which neither candidate
   touches.
2. *"The Gate B qualification is the report's best paragraph and should
   be its headline."* — that deferral is not a performance technique on
   one core is the measured, counter-intuitive, reusable result, and the
   one a future release is most likely to get backwards.

Attempt 2 follows on revision 2.

## Attempt 2 — revision 2 (2026-09-24, blind Opus 5) — FAIL

**The reviewer again reaches Gate B independently**, and again the FAIL is
the document. Seven blocking, six conditional, six minor — and the
heaviest is a finding that makes the report materially better.

| # | finding | the session's own verification | applied in revision 3 |
|---|---|---|---|
| **B-1** | **the rewritten need limb argues from R-PERF3's polling loop, whose window is t = 315–500 s — NOT the window that misses the criterion.** For frames 9250–10250 (`bplcon0=$2000`) the frozen decomposition is audio ≈ 24 %, Denise ≈ 21 %, blitter ≈ 14 %, the 68000 "barely visible" | **confirmed at source**: `docs/research/2026-09-21_performance_evaluation.md:22` pins the phase, `:40–48` prints the decomposition; R-PERF3's own window is `PLATFORM_INPUT_MILESTONE_STATE.md:217` | the limb rewritten a second time: **the deficit DOES lie where the candidates' work is**, and Gate C is refused on economics rather than on the absence of a target. The evaluation document added to the Reads block — this report had been arguing against it without citing it |
| B-2 | §10 Q13 still quoted 3.32× as the machine's speed — the defect attempt 1 raised, in a section §1 says the report avoids | read | deleted |
| B-3 | "1–2 **board capacity** points" — a host figure converted into a board one, which brief §19 forbids by name; R0493 says host points at all four of its sites | read | "HOST points" at both sites, with the citation |
| **B-4** | **the state file was never touched by revision 2's commit** — both its rows still said revision 1, "four measurements", DTP-2 alone, and "3.32× on the board, throttled" | `git show --name-only` | both rows rewritten; **DTP-9 a fourth time, and this time the mirror was a different file** |
| B-5 | "four measurements" survived in two places after B-8 made it seven | read | seven, both |
| B-6 | the owner-set criterion — the whole need limb's premise — was cited to R-AUD1, which does not carry it | read: the benchmarks are `PLATFORM_INPUT_MILESTONE_STATE.md:219`, verbatim at `2026-09-21_performance_evaluation.md:6–7` | recited, and quoted in full |
| B-7 | §10 Q11 restated the join estimate at twice its value (each way, not round trip) — §1 had it right | `mc68000_temporal_analysis.md:281–283` | corrected |
| C-1…C-6 | the "6 + 3 of 135" the record says cannot be formed; §22's fourth constraint class (ARM64/Pi 4) never answered; the report's own acceptance criterion (c) not met by its tables; "sink-gated" stale since R0498; the decision still legislated in three places; ADR-0048's figures without class | each read at source | all applied — including a new ARM64/Pi 4 bullet from R0491 §4.4, and criterion (c) restated to what the report actually keeps |
| M-1…M-6 | the Aminds-residual class, R0492 §2.5's own locator, the joins/waits column swapped against R0494, `step3_stage.txt` by bare filename, B4's producer unmentioned, the phase boundary at t = 200 | read | all applied |

**The finding that improves the report.** B-1 does not move the Gate — the
reviewer says so and the session agrees — but it replaces a false reason
with a true one. The earlier text let a reader conclude that multicore is
irrelevant to the machine's one live deficit; the frozen profile does not
support that, and a future release could have been badly misled by it.
What survives is stronger and simpler: **the reason not to take Gate C is
that you would be choosing an architecture on an estimate**, which is what
§12 said all along.

Attempt 3 follows on revision 3.

## Attempt 3 — revision 3 (2026-09-24, blind Opus 5) — FAIL

One blocking, two conditional, three minor — and **a third reviewer
reaching Gate B independently**. Attempt 2's rows were confirmed applied
in **every** mirror this time, the state file included (B-4's recurrence
closed).

| # | finding | the session's own verification | applied in revision 4 |
|---|---|---|---|
| **B-1** | **the deficit window's decomposition is a SUPERSEDED profile.** The table quoted (audio ≈ 24 %) is pre-R0481; the same document supersedes it in its own addendum, and **R0485 §6 — the first entry in this report's own Reads block — carries the post-R0484 profile of the identical frames**: Denise 27.3 %, blitter 14.3 %, bitplane 11.2 %, 68000 ≤ 10.5 %, **Paula audio 9.4 %** | **confirmed**: `2026-09-21_performance_evaluation.md:138–150` ("after R0481 Paula is down to ~4 %") and `temporal_model_inventory.md:264–285` (frames 9250–10250, four passes, 1,432 samples). The internal giveaway the session missed: this report bounds audio's deferrable mass at "under 4.7 host points", which is half of **9.4**, not of 24 | the table replaced and the limb rewritten a **third** time — and it refuses Gate C more cleanly: the largest term is **Denise**, already exploited same-core and declined cross-core on a representation ground; the blitter is second with a negative worst case; audio is **fifth**, ranked last. Brief §20 and DTP-6 named as what this violated |
| C-1 | the deficit's size (≈ 5 %) contradicts a frozen release of this track: `r0484-bench` read 100/98/98/98 on 2026-09-22 and R0487 §6 puts the margin at **2 %** on that basis | both read at source | both readings named; the later taken as current per DTP-5; R0487's 2 % marked superseded where relied on; the movement recorded as **R0499-OQ1** with an owner, and a host-side hypothesis to test first (R0496's larger CPU slot share in this blit-heavy phase) at no board cost |
| C-2 | §4's coverage sentence lists "the serial port" as a missing row — it is in the table — while **Agnus** is in neither the table nor the list | read | Agnus named with its locators; the serial port's row pointed at |
| M-1 | §12 drops the exactness conditions at the one place the decision is made | read | added |
| M-2 | the board readings and both ladders carry no evidence class, against the report's own criterion (c) | read | tagged |
| M-3 | 1,333,128 without a locator | `main.c:195` | added |

**What the reviewer confirmed with no finding:** all of attempt 2's rows
in all three mirrors; all forty-one line citations re-read at source with
none failing to carry its claim; both ladders matching `step3_stage.txt`
to the digit; §22's twelve sections and §23's fourteen questions present,
answered and traceable; the ARM64/Pi 4 class faithful to R0491 §4.4; and
the decision presented as a recommendation throughout.

**Three independent reviewers, three independent routes to Gate B.** The
third put it this way: the FAIL is the document, not the decision, and
"nothing in the record I read moves the Gate". Attempt 4 follows on
revision 4.


## Attempt 4 — revision 4 (2026-09-24, blind Opus 5) — PASS WITH CONDITIONS

**VERDICT: PASS WITH CONDITIONS**, and the reviewer's own framing of why
it is not a FAIL: *"Every condition below is a one-sentence or one-row
repair in the surrounding prose and the registers; none touches a figure,
a citation, or the Gate."* **A fourth independent reviewer reached Gate B
independently, from A–H, before reading §12.** Presented as a
recommendation for Francesco's approval; this review does not pass the
release through Gate 2.

| # | finding | the session's own verification | applied in revision 5 |
|---|---|---|---|
| **B-1** | **the Reads block still certifies the superseded document as unique** — "the only document in the record that decomposes the heavy phase's host time by subsystem", which revision 4 itself falsifies (R0485 §6 decomposes the identical frames later, and R0490 `:710–716` / `:786–792` carry the same 14.3 and 9.4). The un-repaired half of attempt 3's B-1: it steers a later reader back to the pre-R0481 table | read at source: R0485 §6 and both R0490 ranges carry the claim; the Reads block was untouched by revision 4's commit, which is exactly how the reviewer found it | clause replaced — the document is now cited as the **pre-R0481** one revision 3 wrongly quoted, with its own addendum's supersession and R0485 §6 named, and the uniqueness claim withdrawn |
| C-1 | **the recorded citation pass predates six of the report's citations** — it is dated *revision 2*, and revisions 3 and 4 added `PLATFORM_INPUT_MILESTONE_STATE.md:227`, `mc68000_temporal_analysis.md:330`, `temporal_model_inventory.md:264–285`, `2026-09-21_performance_evaluation.md:138–150`, `demo_capture_uart.txt:61–67`, `src/hal/rpi4/main.c:195`. The reviewer re-read all six and each carries its claim, so nothing factual is wrong — but DTP-3's trigger is an artifact submitted without a citation pass, and a pass that overstates its own coverage fires it | all six confirmed at source | block re-dated to revision 4 and the six named as re-read; the DTP-3 reading recorded explicitly |
| C-2 | **R0499-OQ1 is announced as "recorded as an open item" but entered in no register** — it appears in the analysis's prose and in the DTP file's §4 narrative row, and in neither §8's register nor `PLATFORM_INPUT_MILESTONE_STATE.md`. When R0499 freezes, the DTP file becomes closed history and a regression on benchmark 1, plus the supersession of R0487 §6's 2 %, is left with no live owner | confirmed: §8 carried DTP-1…DTP-10 only, and the R0496 ledger row recorded the sitting without the movement | an **R0499-OQ1** row added to DTP §8 (owner Custom Chipset, host-profile trigger) **and** carried into `PLATFORM_INPUT_MILESTONE_STATE.md`'s live register beside the `r0484-bench` reading it disagrees with; the R0496 ledger row now names the movement and points at it |
| C-3 | **the need limb conflates the two benchmarks and quotes headroom as a deficit** — §1 says "The real workload does not meet it" and offers 1.15–1.26×, but (i) that is headroom *above* real time, and R-PERF1's own trigger records the minimum as "EXACTLY the RTF-3 criterion … with zero margin" — thin, not missed; (ii) benchmark 2 is recorded **met** after the write (`:220–221`). Only benchmark 1 is missed. §13.3 states this correctly; §1 and the mirror did not | both readings confirmed at `PLATFORM_INPUT_MILESTONE_STATE.md:214` and `:220–221` | both files rewritten: benchmark 1 missed, benchmark 2 met, and the 1.15–1.26× restored in its own paragraph as the **thinness of the margin, never as the miss** |
| C-4 | **attempt 2's B-3 (host points, never board points) is unapplied in one mirror** — the Release Document says "a **1–2 point loss**" unqualified, in a paragraph of board ratios, where the analysis and the state file both say HOST and brief §19 forbids the conversion by name | confirmed: analysis `:139`/`:516` and the state file say HOST; the mirror did not | mirror corrected to "**1–2 HOST point** loss" with `parallelism_candidates.md:95` and the §19 prohibition named |
| M-1 | **§7's slack map carries no locator**, against the report's own criterion (c), which promises the tables of §4 **and §7** are indexes that carry theirs | confirmed: §4's table and R0494 §4's budget carry locators; the slack map did not | locators added (R0493 `:79–86`, `:178`; R0490 `:610`; R0487 `:242`), with the blitter row's mean-derived basis named |
| M-2 | **the header's revision history stops at revision 2** — the document is revision 4 and attempt 3 happened; §1's parenthetical and this log carry it, so a reader who reads on is not deceived, but a reader of the header alone undercounts the review | confirmed | header extended through revisions 3, 4 and 5 |

**What the reviewer confirmed with no finding:** attempt 3's rows in
every mirror, the replacement table faithful to
`temporal_model_inventory.md:264–285` **cell for cell** (including the
merged 6.9 % = 2.0 + 1.1 + 1.6 + 2.2); a **repository-wide
superseded-figure sweep** — every host and board figure checked against
the latest frozen source for the same quantity, not a sample — finding
no second instance of attempt 3's error class, and confirming that no
host profile of frames 9250–10250 later than R0485's exists anywhere in
`releases/` or `docs/`; **all sixty-eight line citations re-read at
source, every one carrying its claim**; both R-PO ladders matching
`step3_stage.txt` to the digit; §22's twelve sections and §23's fourteen
questions present, answered and traceable; the matrix's arithmetic; and
the decision presented as a recommendation in all six places.

**The reviewer's own reading of the Gate**, reached before §12 was read:
Gate D fails on the graph's shape (one clock, one bus, one register file,
one chip RAM; three sparse-observer edges, one already exploited
same-core, one a representation question, one never profiled with a sink
attached — no second independent domain); Gate C fails on its own
wording, which requires domains justified architecturally **and**
economically, because the deciding quantities are unmeasured and no core
other than Core 0 has ever executed Aminds code (`boot.S:24–32`); Gate A
understates what the instrument produced. **Gate B with the report's
qualification is the only gate the record supports**, and the corrected
need limb does not move it.

**And a conclusion the reviewer drew on its own, which this release
adopts:** *no new ADR is owed by R0499.* Manifest §7.5's triggers are
untouched — no component added or removed, no layer or HAL contract
changed, no state ownership moved, no CPU state created; the release
makes no `src/` change at all, by the track's own §5 exclusions. The
boundaries the report *touches* it only describes from already-ratified
sources. The Gate choice becomes Roadmap text at the V0.2 session; if it
ever needs a durable architectural record, that is the V0.2 session's
ADR, not this release's.

**Four independent reviewers, four independent routes to Gate B.**

## Attempt 5 — revision 5 (2026-09-24, blind Opus 5, CONFIRMING) — FAIL

A confirming review, asked to do two things: re-verify that each of
attempt 4's seven conditions actually reached **every** mirror, and
review the document afresh. **It earned its place: two of the seven had
not landed, and one of the report's own claims turned out to be an
over-reach rather than a bookkeeping slip.** A fifth reviewer reached
Gate B independently from A–H before reading §12.

| # | finding | the session's own verification | applied in revision 6 |
|---|---|---|---|
| **B-1** | **attempt 4's C-3 unapplied in the DTP state file**: `:86` still said the machine misses "Francesco's **two** benchmarks", the exact sentence C-3 was raised against — while the same row, 1,400 words later, said benchmark 2 is met. `git diff` confirms revision 5 rewrote only the row's tail | confirmed at source, and at `PLATFORM_INPUT_MILESTONE_STATE.md:220–221` | rewritten: benchmark 1 missed, benchmark 2 met after the write, with the locator |
| **B-2** | **§7's ledger row never updated** — `:125` still read "**rev 4**", with no attempt 4, no PASS WITH CONDITIONS, no corrected need limb. The Reads block declares §7 a read, so it is a declared mirror | confirmed | row taken to revision 6 with the full review history, the benchmark split and R0499-OQ1 |
| **B-3** | **"the brief's §5" does not carry the exclusion (§6.4).** `00_brief.md:163` — §5 is "S2′ is the reference experiment". The exclusions are **§21** (`:804`). The slip is traceable: the *state file's* §5 restates them, and the report kept the restatement's number | confirmed by opening both: §5 is the reference experiment, §21 is "Explicit exclusions" | corrected in both mirrors to §21 with `00_brief.md:804`, and the restatement named as the source of the confusion |
| **B-4** | **"larger than either Class D candidate's expected gain" is false on the report's own figures.** As percentages the HAL's 8.3–9.1 % [I, board] against the blitter's expected ≈ 9–10 % [I, host] is **backwards**; as points it is the host-to-board conversion **brief §19 forbids by name**, which this same report flags twice. R0491 makes no such comparison | confirmed: `hal_execution_boundary.md:565–575` carries the lower-bound statement alone; the inference was this report's own | **claim withdrawn**, and the withdrawal written in full rather than silently deleted — the two quantities are not comparable, and this was the one place the report over-claimed |
| **B-5** | **R0499-OQ1 attributes t = 180–195 s to the 2026-09-22 reading; its own source says t = 185–200 s.** "Same frames" is right; the shared t-window is not — the two images are offset ~5 s | confirmed decisively by the raw capture: `capture3_demo.txt:14–17` prints 100/98/98/98 at t=185 frame=9262, t=190, t=195, t=200 frame=10013 | both register rows rewritten to "same FRAMES (9250–10250)" with each image's own t-window and the capture's locator |
| **B-6 — REFUSED, then its real defect repaired** | reported as §6.4 **fabrication**: "`$4400` appears nowhere in the repository", after a repo-wide sweep | **the finding does not survive.** `$4400` appears twice, both predating this report: `docs/research/2026-09-21_performance_evaluation.md:25` ("15500+, `$4400`, raster wait \| 96–97 \| 0.965×") and `R0481_Audio_Countdown_Fast_Path.md:68`. The reviewer's sweep missed both | the fabrication charge is refused **and the refusal recorded in the report itself**, so a later reader can check it. But a real defect sat inside the wrong diagnosis: the figure carried no citation and no class, which criterion (c) requires and DTP-1 makes a trigger. Both added |
| C-1 | "six repairs" where the conditions are seven | confirmed against four mirrors | "seven" |
| C-2 | OQ1's trigger still said "on the same guest workload", which commit `bc38a406` had already recorded as unattainable and replaced with identical Amiga time | confirmed — the register row carried both wordings | the report and the earlier half of the register row restated |
| C-3 | "the need limb, **twice** corrected" — it was rewritten at revisions 2, 3, 4 and 5, and the Release Document says "three" | confirmed | "corrected FOUR times (revisions 2, 3, 4 and 5)" |
| M-1 | `am_bus.c:220` is R0491's pre-R0498 locator and today points at R0498's comment | confirmed; the report already corrects the substance two sentences later | annotated "R0491's pre-R0498 line numbering" |
| M-3 | "R0487 §8 `:459–460` carries **two further** non-historical entries" reads as exhaustive; `:459–462` carries **four** | confirmed by opening the four rows | "`:459–462` carries **four** … **none** is about a temporal distance" |
| M-4 | the ledger calls R0494 "OPEN 2026-09-23" while §4 says FROZEN 2026-09-24 | confirmed | corrected |

**And the sweep caught a sixth instance before this revision shipped.**
Running the old-text grep that DTP-9 prescribes — for the OLD wording,
across every mirror — showed C-2 still half-applied: both register rows
carried "on the same guest workload" in their earlier half while their
tails carried the replacement, exactly the double-wording the reviewer
had flagged. Repaired, and re-swept to zero. This is the first instance
of DTP-9 in this release found by the session rather than by a reviewer,
and it was found by doing the one thing the lesson already said to do.

**The lesson this attempt bought, and it is not a new one.** DTP-9 has
now recurred five times in this release alone. Every previous instance
was found by a reviewer; the discipline that would have caught all five
is the one DTP-9 already states and this session kept not doing —
**after applying a repair, grep every mirror for the OLD text, not the
new.** Revision 6's sweep does exactly that, and it is recorded in the
citation pass.

**What the reviewer confirmed with no finding:** the other five of
attempt 4's seven conditions applied in every mirror, each re-verified at
source (including all seven of §7's new slack-map locators, opened one by
one, and `parallelism_candidates.md:95`); ~70 line citations opened, of
which only the three named above fail; a full DTP-6 superseded-figure
sweep finding nothing newer than R0485 §6 for the host profile,
`r0496-bench` for the board reading, or `step3_stage.txt` for the R-PO
ladder; the arithmetic, including 6.11 CCK = 1.723 µs, 382 CCK =
107.7 µs, 8 CCK = 2.256 µs, and Gate C's 5 + 2 = 7; §22's twelve sections
and §23's fourteen questions; and no host-to-board conversion anywhere
**except** B-4's, which is now gone.

**Five reviewers, five independent routes to Gate B.** The reviewer's own
closing: *"the FAIL is the document, not the decision."*

## Attempt 6 — revision 6 (2026-09-24, blind Opus 5, CONFIRMING) — FAIL

Three blocking, five conditional, five minor — and **the reviewer
independently adjudicated attempt 5's refused `$4400` finding and upheld
the refusal**, having swept the repository itself and opened both
occurrences. That is the outcome a recorded refusal is for.

| # | finding | the session's own verification | applied in revision 7 |
|---|---|---|---|
| **B-1** | **DTP-9's SEVENTH recurrence, at two sites.** (a) The DTP state file's §4 letter-I row still said revision 5, "attempt 4 PASS WITH CONDITIONS", "Four independent reviewers" — attempt 5's B-1 had repaired the *benchmark sentence inside the row* and left its tail, so §4 sat two attempts behind §7's `:125` in the same file. (b) The analysis's own **acceptance block** said attempt 4's seven were "applied as **this revision**" — they were applied as revision 5 — and omitted attempt 5 entirely, so the document's header and its validation clause disagreed | both confirmed at source | both rewritten; the row now carries all six attempts, and the acceptance block names revision 5, revision 6 and the refused finding |
| **B-2** | **the forbidden conversion survived in §1 in its STRONGER form.** Attempt 5's B-4 removed "larger than either candidate's expected gain" from §6; §1 still said the blitter's "**expected case would cover the deficit**" — a HOST-side ≈ 9–10 % set against a BOARD-side ≈ 5 % `ratio` shortfall, which is brief §19's prohibition as a **sufficiency claim**, the strongest form of it | confirmed: `parallelism_candidates.md:92–93` is `[I, host]`; the deficit at `:231–240` is `[M, board]`; and this report refutes the comparison itself at `:526–535` | withdrawn, with both environments named and §19 cited — and §6's withdrawal cross-referenced, so the two now agree |
| **B-3** | **a §6.4 misattributed citation in BOTH register rows, and it is mine.** They cite R0487 `:242` for "the Workbench boot is not blit-heavy — one grant per 47.6 CCK, 99.2 % STOP". `:242` is the **demo's heaviest-phase** row (one per 6.11); the Workbench row is `:244` | confirmed by opening both lines: `:242` "Capricorn One, heaviest phase (9250–10250) … one per 6.11"; `:244` "Kickstart screen, `Wb13_1.adf` (3500–4500), 99.2 % STOP … one per 47.6" | corrected to `:244` in both rows, with `:242` named as the wrong row and why it says the opposite. **A wrong locator inside the right table is the hardest kind to catch by reading; the only defence is opening it** |
| C-1 | the citation pass was stale again — headed revision 4 while revisions 6 and 7 added seven citations; and the review log claimed a sweep "recorded in the citation pass" that the block did not carry | confirmed, and the claim was mine | pass re-dated to revision 7, the seven named as read at source, and the DTP-9 old-text sweep actually written into it |
| C-2 | the round-trip convention stated at half its multiplier: "99 hand-offs priced as full round trips … 0.04–0.2 %" — 99 round trips are 0.02–0.1 %; the doubling comes from each hand-off's TWO transfers | confirmed verbatim at `parallelism_candidates.md:89–91` | restated with the two transfers named and the source quoted |
| C-3 | attempt 5's table in this log has no M-2 row | confirmed — the reviewer's numbering skipped it | noted here: attempt 5 issued M-1, M-3, M-4; there was no M-2 |
| C-4 | attempt 5's C-3 landed in one mirror only — the Release Document still said "Three revisions argued this limb wrongly", and undercounts on its own ordering | confirmed | "FOUR revisions", with the benchmark conflation added as the fourth |
| C-5 | two figures without their class, one placed beside a figure of the other environment — exactly the juxtaposition that invites B-2 | confirmed | both tagged, and Q13 now names the two environments explicitly and says §19 forbids the subtraction |
| M-1 | Q12's "12 of 135" is R0467's ladder and DTP-10's trigger fires on it, with no pointer to §6's both-ladders treatment | confirmed | cross-referenced, both ladders quoted at the point of use |
| M-2 | `R0481_Audio_Countdown_Fast_Path.md` cited bare, in a directory whose name differs from the file's | confirmed | full path given, with the mismatch noted |
| M-3 | the Reads block enumerates §8 as "DTP-1…DTP-10"; §8 now also carries R0499-OQ1, which this release filed there | confirmed | added |
| M-4 | **the OQ1 control run had no printed evidence in the tree** — its figures lived only in two register rows, against DTP-6's "a line the instrument PRINTS" | confirmed | the instrument's raw output committed at `docs/research/oq1_control_2026-09-24.txt` and cited from both rows |
| M-5 | the `$4400` phase's `ratio` 96–97 is that phase's **pre-R0481** reading, and the very line cited beside it projects the same phase to ~1.16× | confirmed; no later board capture reaches t = 315–500 s, so it is not a DTP-6 supersession — but it is the class DTP-6 guards | named in the text rather than left silent |

**The refusal, upheld.** Attempt 6 swept the repository independently and
found `$4400` exactly where attempt 5's charge said it was not, quoted
verbatim and correctly, with the `[M, board]` tag justified by the source
table's own column header. Its verdict: *"The session was right to refuse,
and right to repair the real defect that sat inside the wrong
diagnosis."* **This is why a refused finding is written into the report
rather than dropped** — the next reviewer could check the refusal as
easily as the repairs, and did.

**And the sweep caught an eighth DTP-9 instance before this shipped.**
The prescribed old-text grep found "Five reviewers, five" still standing
in two mirrors after the count had become six. Repaired and re-swept to
zero. Two of the last three instances were caught by the session rather
than by a reviewer, which is the first time in this release that has
been true.

**Six reviewers, six independent routes to Gate B.** No reviewer across
seven revisions has ever proposed a different Gate.

## Attempt 7 — revision 7 (2026-09-24, blind Opus 5, CONFIRMING) — FAIL

Three blocking, five conditional, six minor — and **one of the three was
substantive rather than bookkeeping, the first since attempt 5's B-4.**
A seventh reviewer reached Gate B independently.

| # | finding | the session's own verification | applied in revision 8 |
|---|---|---|---|
| **B-1** | **DTP-9's NINTH recurrence**: the review history stale in three mirrors — §7's ledger row `:125` (the row attempt 5's B-2 already repaired) still at revision 6 and narrating five attempts while asserting "six reviewers, seven revisions"; the analysis's header stopping at revision 6; the acceptance block excluding the most recent review | confirmed at all three | all brought to revision 8 / attempt 7 |
| **B-2 — SUBSTANTIVE** | **R0499-OQ1's two board readings are of the same PHASE, not the same FRAMES, and the stated cause is falsified.** The rows claimed "Same FRAMES (9250–10250)" and explained the 5 s offset by "the two images' t-windows differ by ~5 s because their boots do" | **the captures are decisive, and I opened them.** Both print an **identical** `t=5s frame=250 pc=$00000656 dmacon=$03D0 bplcon0=$1000` — the boots do **not** differ. `demo_capture_uart.txt` prints `frame=` **only at t = 5 s** (2 occurrences in the whole file, both there), so the cited `:61–67` cannot carry a frame range at all — DTP-6. And the phase boundary moved: `$2000` first appears at t=180 on `r0496-bench` and t=185 on `r0484-bench`; it ends at `$6400` at t=200 and t=205 respectively | both rows rewritten to **same PHASE**, with each run's own t-window, the printed frames where they exist and the arithmetic where they do not. **And the finding turned out to SUPPORT the open item**: the phase arriving ≈ 250 frames earlier after R0496 is corroborating evidence, because the demo's replayer advances on CPU work and a guest given more bus slots gets through its own script sooner in Amiga time |
| **B-3** | **`R0490 D3` is a label R0490 does not carry** (§6.4). Every `D3` in that document is an ADR reference or the blitter's **D3 flush step** | confirmed by sweeping the token; the Class B verdict is carried at `:51–53` and `:1003`, the mass at `:861` | relocated, with the wrong label named so the error is not silently absorbed |
| C-1 | attempt 6's C-5 landed in one mirror only — the Release Document still set 8.3–9.1 % against ≈ 9–10 % untagged, the juxtaposition that invited attempt 6's B-2 | confirmed | both tagged, §19 named |
| C-2/C-3/C-5, M-3, M-4 | five figures missing an environment or a class, several of them the very figures whose environment was load-bearing in two withdrawn claims | each confirmed against its tagged twin elsewhere | all tagged |
| C-4 | disclosure asymmetry: the `$4400` phase is disclosed as pre-R0481 with no later capture, but the deficit window's profile is not disclosed as predating R0496–R0498 — although **R0499-OQ1 is precisely the claim that R0496 moved that window** | confirmed; no later host profile exists, so DTP-6 is satisfied and the asymmetry is the finding | disclosed, with the parallel to §5 named |
| M-1 | a spliced clause in the DTP row: attempt 4's "seven repairs…" tail attached to the sentence about the refused finding | confirmed | separated |
| M-2 | "R0487 §8 `:459–462` carries **four**" — the non-historical rows continue at `:463` and `:464` | confirmed by printing the class column for `:458–466`: `:459` convention, `:460` residual DS-2, `:461–:464` four architectural, `:465` a measured bound outside the classification | "`:459–464` carries **six** … one convention, one residual, **four** architectural". This is attempt 5's M-3 recurring with a new number, which is its own lesson about exhaustiveness claims |
| M-5 | the Reads block omits `oq1_control_2026-09-24.txt`, which this release committed | confirmed | added |
| M-6 | the OQ1 hypothesis's "≈ 5 colour clocks instead of 8" carries no locator and no class — it is a derivation from ADR-0036 A2, not a measurement | confirmed | cited to A2 and tagged `[D]` |

**The instrument was repaired, not just the prose.** B-2's consequence is
not editorial: `tools/research/oq1_grant_cadence.sh` selected its window
by frame number, so it would have profiled **different demo content** on
the two sides and answered a question nobody asked. It now anchors on
`bplcon0=$2000`, and its header states why, with the captures' evidence.
**A wrong measurement design is worse than a wrong sentence, because it
produces a number that looks like an answer.**

**And the sweep caught the same error in a third mirror.** After the two
register rows were repaired, DTP-9's old-text grep found "the same frames
read `ratio` 100/98/98/98" still standing in the DTP file's §4 row — a
site neither the reviewer nor I had listed. Repaired and re-swept to
zero. **Three of the last four DTP-9 instances were caught by the session
rather than by a reviewer.**

**The refusal upheld a third time.** Attempt 7 independently re-opened
both `$4400` occurrences and confirmed the `[M, board]` tag is justified
by the source table's own column header.

**Seven reviewers, seven independent routes to Gate B.**

## Attempt 8 — revision 8 (2026-09-24, blind Opus 5, CONFIRMING) — FAIL

Four blocking, five conditional, seven minor. **The important one is not a
mirror or a citation: it refuted a CONCLUSION revision 8 had built on top
of attempt 7's own correction.** An eighth reviewer reached Gate B
independently.

| # | finding | the session's own verification | applied in revision 9 |
|---|---|---|---|
| **B-1 — the "corroborating evidence" inference is not derivable, and its premise is false** | revision 8 claimed the `$2000` phase also **begins** ≈ 250 frames earlier after R0496 and called this corroboration, on the ground that "the demo's replayer advances on CPU work" | **all three legs confirmed at source.** (a) `capture3_demo.txt` is a partial **TRANSCRIPTION** by its own header and **has no sample between t = 125 s and t = 185 s** — while that same header proves the samples existed (`max_step_cck … 243 (t=125s..180s)`). The `r0484-bench` phase start is bounded only to (125 s, 185 s]: **I was using absence of data as data.** (b) The premise is **falsified by this repository's own frozen trace of this very demo**: `releases/R0495_Demo_Audio_Gaps/docs/gate0_research.md:50–51` puts the replayer's row tick on **VERTB, every 4 frames**, with a CIA-B one-shot — Amiga-time locked, not CPU-work locked. More bus slots let a channel loop finish before its timer fires; they do not advance the script. (c) At 5 s sampling the only derivable quantity is the phase **END**, moving somewhere in (0, 10) s — one bin | **withdrawn in all five mirrors and in the instrument's header.** Only the end shift survives, recorded as a bare observation that settles nothing. **Third over-reach of one class in this release, and the class never varies: an inference never checked against the source** |
| **B-2** | the **frame-anchored trigger survived in the primary artifact** — `architecture_decision.md` still prescribed "a host profile of frames 9250–10250", the design attempt 7 condemned, while both registers had moved to phase-anchored | confirmed | replaced; and the recorded DTP-9 sweep now covers `tools/` and `docs/research/`, not only the three `.md` mirrors — **that omission is exactly why this survived** |
| **B-3** | attempt 6's `:242`→`:244` repair **never reached the committed instrument**: `oq1_grant_cadence.sh` still cited R0487 `:242` for the Workbench cadence | confirmed by opening both rows again | corrected. Same cause as B-2: the sweep had never looked outside `.md` |
| **B-4** | the attempt counts were wrong in two mirrors — "Four FAIL (attempts 1, 2, 3 and 6)" counts six attempts as four and double-counts attempt 6; "Blind Gate 2, SIX attempts" in a row narrating seven | confirmed | corrected to seven FAIL of eight attempts |
| **C-1** | **the instrument does not deliver the anchoring its header claims.** `run_guest_perf.c` emits a FIXED 250-frame grid aligned from frame 0 and samples `bplcon0` **once per window**; so filtering rows on `$2000` selects *frame-anchored* windows at different phase-relative offsets (up to 249 frames), first and last straddling the boundary by different amounts | confirmed by reading `run_guest_perf.c:65–84`: `next += 250`, one `m.chipset.bplcon0` per boundary | the script now reports a **phase-relative index** per window and marks the straddling first and last as not comparable |
| **C-2 — the instrument cannot resolve the effect it exists to detect, and my own committed control says so** | at guest workloads identical to ±0.23 %, per-window `host_ms` differs run to run by −2.50 %, +0.06 %, +1.61 %, +0.08 %, +2.48 %, +1.31 %, −0.19 %, −0.35 % | **recomputed from the committed file: a 4.97-point spread, against the ≈ 3-point board movement the item must explain.** My "noise, as expected" was *asserted*, not measured against that spread — and the data refuting it was in the file I had committed an hour earlier | the trigger now requires **N ≥ 5 passes per build with mean and spread per window**, and `OQ1_PASSES` implements it; a difference inside the spread is **no result** |
| C-3 | a transcription's silence attributed to the instrument: "prints `frame=` only at t = 5 s" — the board prints it on every line; the committed file elides invariant fields for width | confirmed | restated, and the numbers noted as recoverable from Francesco's full capture at no board cost |
| C-4 | attempt 7's M-6 landed in the registers only, and the **≈ 5** is still not derivable from A2 as printed | confirmed: the **8** is measured (R0495 `:20`); the ≈ 5 is asserted at `PLATFORM_INPUT_MILESTONE_STATE.md:231` | tagged `[I]` in the analysis with both sources named, and explicitly **not** carried as derived |
| C-5 | the last environment crossing is unlabelled — a board deficit placed by a host profile | confirmed **not** to be §19's forbidden numeric conversion, and licensed by `mc68000_temporal_analysis.md:327–329` and `PLATFORM_INPUT_MILESTONE_STATE.md:219` | tagged `[I]` and both licences cited |
| M-1…M-7 | `:329–330`; `:465–466` (**third** exhaustiveness correction of one sentence); the derived-frames upper end; DTP-5's board-vs-board extension; the un-extended sweep list; a run-together sentence; and the control's "cannot exercise" overstating what its own diverging `pc` shows | each confirmed | all applied |

**What this attempt is really about.** Attempt 7 forced a correct
correction. Revision 8 then *built a conclusion on it* — and the
conclusion was made the same way as the two claims already withdrawn:
by reasoning from what the numbers seemed to mean rather than by opening
the source. The capture that would have refuted it was cited three lines
away; the trace that falsifies the premise is a frozen release of this
same session's own work. **A repaired instrument with a wrong conclusion
attached is worse than either alone, because it turns an honest open
item into a half-answered one.**

**And C-2 is the sharper lesson.** The evidence that my own instrument
could not resolve the effect was sitting in the control file I committed
to satisfy a previous finding. Committing the raw output is what made it
checkable — by the reviewer, and now by anyone.

**Eight reviewers, eight independent routes to Gate B.** No reviewer has
proposed a different Gate across nine revisions.

## Attempt 9 — revision 9 (2026-09-24, blind Opus 5, CONFIRMING) — FAIL

Four blocking, six conditional, four minor. **Two of the four are the
worst kind this release has produced: a finding applied WITHOUT opening
the source it was about, which made a correct document wrong; and a
committed instrument that prints incorrect numbers silently.** A ninth
reviewer reached Gate B independently.

| # | finding | the session's own verification | applied in revision 10 |
|---|---|---|---|
| **B-1** | **the withdrawn "corroborating evidence" claim survives in FIVE mirrors** — the Release Document's V0.2 handover item and its Gate 2 section, both DTP rows, and **the committed instrument's own header**, whose epilogue then says "Do NOT read a phase-start shift as corroboration — **see the header**". The tool pointed a future reader at the header for the refutation, and the header carried the claim | confirmed at all five | withdrawn everywhere, in reported speech; the instrument's header now carries the three-count refutation instead |
| **B-2 — a finding applied without opening the ADR it was about** | revision 9 wrote that the **≈ 5 colour clocks** is "NOT derivable from ADR-0036 A2 as printed … carried as inferred, never as derived", citing `PLATFORM_INPUT_MILESTONE_STATE.md:231` | **both halves false, and I opened the ADR this time.** `docs/adr/0036-blitter.md:1574` **states it**: "one access per 5 colour clocks at either request phase"; `:1575–1578` **derives** it (three unsatisfied clocks plus ADR-0015 D4's two-clock access, parity-independent) **and cross-checks it against a V2 trace of 1,454 CCK over 275 bus cycles, 5.3**; `:1679` restates it. And `:231` is **R-AUD1**, a different item — the figure is at `:228` | restored to **[D]** with the ADR's own derivation and cross-check cited. **The two register rows had `[D]` right all along and were left alone; the analysis was "corrected" into an error.** This was attempt 8's C-4 applied on trust, against this release's own stated rule that every finding is verified at source before it is applied — the rule exists precisely because a reviewer can be wrong, as attempt 5 already proved |
| **B-3 — the committed instrument cannot print a correct number** | its awk indexed fields positionally, but `run_guest_perf.c` pads every field with printf widths | **reproduced.** A real line splits as `$4="host_ms="`, `$5=<the number>`, `$6="steps=…"`, and the indices shift with the magnitude of the numbers. The reducer read `$4` as `host_ms` and `$5` as `steps`, so it printed the window's **end frame** in the mean_ms column and the literal string `host_ms=` in the steps column — silently, no error | rewritten to **parse by key**, with `LC_ALL=C` (an `it_IT` locale prints a decimal comma and breaks the arithmetic just as silently), and **tested against realistic padded output including the width-shift case** before committing. `sst[i]` now means mean_steps, not the last pass's |
| **B-4** | the citation pass dated to revision 8 in a revision-9 document; "all seven reviews" where there had been eight; DTP-9's recurrence count stale | confirmed | re-dated, corrected to nine reviews and twelve recurrences |
| C-1 | the recorded sweep could not be run as written: `"frames 9250–10250"` occurs legitimately at `:374`, in `NEXT_BENCH_SITTING.md` and in five frozen releases, and the list already contained `"corroborating evidence"` — which **would have hit** the Release Document. So for revision 9 the sweep was *declared, not run* | confirmed, and it is the direct cause of B-1 | the term narrowed to `"profile of frames 9250"`, `"corroborat"` added, and the sweep actually run across `.md`, `.sh` and `.txt` |
| C-2 | the "4.97-point single-run spread" is one pass of each build, not a same-build run-to-run spread | confirmed — every figure recomputed from the committed lines and exact | renamed in all four places; the operational conclusion (N ≥ 5) is unaffected |
| C-3/C-4/C-6 | the tool's header and the Release Document said it "discards" straddling windows and reports means; the code only annotates, and `steps` was the last pass's | confirmed | header and Release Document corrected to "marks, for the reader to exclude"; mean_steps computed; the dead `pass1 → .txt` line removed; the control's provenance restated as one `run_guest_perf` pass per build |
| C-5 | the Release Document carried the board-deficit-to-host-profile bridge without the disclosure its own analysis carries | confirmed | the clause carried across with both licences |
| M-1…M-4 | the 6.9 % is this report's own sum of four cells R0485 prints separately (DTP-4); `R0495 :20` named no file; `length()` portability; the locale | each confirmed | tagged `[C]` with the four cells named; full path given; the rewrite tracks `last` explicitly so `length()` is gone; `LC_ALL=C` added |

**Two lessons, and the second is new.**

**One: a review finding is evidence, not instruction.** B-2 happened
because attempt 8's C-4 was applied on trust. This release had already
proved a reviewer can be wrong — attempt 5's `$4400` fabrication charge
was refused and upheld four times — and the rule "every finding verified
at source before it is applied" was written down in this very document.
It was not followed once, and it turned two correct register rows and a
correct classification into a wrong one.

**Two: a batch edit that aborts mid-way loses its earlier edits
silently.** Twice in this revision a Python edit batch hit a failed
anchor and exited *before* writing, discarding repairs already made in
memory and reporting only the anchor error — which is how the
instrument's header kept its withdrawn claim after being "repaired". The
DTP-9 register already records this exact mechanism from ADR-0036 A2's
errata. **Every batch now pre-checks all anchors and writes only if all
of them resolve.**

**Nine reviewers, nine independent routes to Gate B.** The reviewer's
own summary: the analysis is "in the best shape it has been in — I found
no defect in the Gate, the economics limb, the need limb, or the ~90
citations I opened."

## Attempt 10 — revision 10 (2026-09-24, blind Opus 5, CONFIRMING) — **PASS WITH CONDITIONS**

**The first non-FAIL since attempt 4**, on a document nine reviews had
worked over. A tenth reviewer reached Gate B independently. Its own
summary: *"Nine reviews have removed every substantive defect I can find:
the figures are right, the citations hold, the instrument works, the Gate
is right, and the three withdrawn claims are correctly withdrawn while
the one wrongly withdrawn claim is correctly restored."*

**What this reviewer did that none of the previous nine did.** It
**compiled `run_guest_perf.c` itself** and ran it on the real ROM and
`Wb13_1.adf` — and the `steps` it measured (7629019, 15074064, 12891777,
13275900, 15483899) are **identical digit for digit** to the "after"
column of this release's committed control file. That independently
establishes `docs/research/oq1_control_2026-09-24.txt` as genuine,
reproducible data rather than a transcription. It also **wrote its own C
generator** emitting the identical printf format with 4- and 5-digit
frames and 6/7/8-digit `steps`, and ran the committed awk against it,
rather than taking the session's word that the parser had been tested. It
could not make the tool print a wrong number.

| # | condition | the session's own verification | applied in revision 11 |
|---|---|---|---|
| **B-1** | **DTP-9's thirteenth: revision 10 repaired the analysis and the instrument and did not walk the prose mirrors.** Attempt 9 is absent from the Release Document, both DTP rows and the analysis header; the counts read "eight attempts", "Seven FAIL", "Eight reviewers" | confirmed at all five sites | all brought to ten attempts / eight FAIL / two PASS WITH CONDITIONS / eleven revisions, with attempt 9's two serious findings narrated where a reader meets them |
| **C-1** | attempt 9's own C-2 rename did not reach two mirrors **or the epilogue the tool PRINTS** — `:161` still said "4.97-point single-run spread", the exact phrase C-2 named, while the header's correction never reached stdout | confirmed | renamed everywhere, stdout included |
| **C-2** | **the committed instrument printed a garbled sentence**: `:163–164` emitted "…not in the record, and the demo's / and the demo's replayer is VERTB-driven…" | confirmed — and it is the *same* mechanism as attempt 9's own lesson 2, in the same file: an edit that landed badly | the duplicated fragment dropped |
| M-1 | the 1.15–1.26× range quoted without the vintage its source attaches — R0491 `:567` dates that reciprocal **pre-R0483** | confirmed; and confirmed that **no later unpaced reading of this workload exists**, so nothing is superseded | dated, with the "nothing supersedes it, but it is not the machine today" disclosure |
| M-2 | "settles nothing either way. **And and** the instrument…" | confirmed | fixed |
| M-3 | "no frame range is derivable … — by the `ratio=100` arithmetic … ≈ 8,990–9,740" reads as self-contradiction | confirmed | "though, **by computation rather than by print** [D]" |
| M-4 | the reducer never checks that each phase-relative index received `PASSES` samples — cheap insurance in a tool whose last two defects were both silent | confirmed | an `n` column added and **re-tested against padded input including the 5-digit frame width shift** |

**The reviewer's three independent adjudications, all upholding the
record.** (1) The **≈ 5 colour clocks restored to [D] is correct, and the
demotion was the error** — it opened ADR-0036 A2 itself and found the
statement, the derivation and the V2 cross-check. (2) The **phase-start
withdrawal is correct and not an over-correction**: it confirmed the two
start intervals — (125 s, 185 s] and (175 s, 180 s] — **overlap**, so no
start offset is derivable at all, and that R0495's VERTB finding
falsifies the CPU-work premise. (3) The **HAL over-claim withdrawal was
required, not defensive**. And `$4400` stays refused — **upheld a fifth
time**.

**One tension the reviewer checked and declined to raise**, recorded here
because it is a real reading of the corpus: R0491 `:573` calls the
presentation pipeline "a Class C form for the PLATFORM's work", while
this report says no Class C candidate exists in the machine **or on the
platform**. R0493 — the classification authority, and later — makes that
clause deliberately and re-classes the presentation work **D**, because
it is conditional on a release that does not exist. This report follows
the later release, which is what DTP-5 requires.

**Ten reviewers, ten independent routes to Gate B across eleven
revisions. No reviewer has ever proposed a different Gate.**
