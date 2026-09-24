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

