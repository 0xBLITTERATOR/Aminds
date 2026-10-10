# R0538 Go/No-Go - Gate 0 research record (2026-10-10)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`). The Gate Model Policy default; R0533 §4.1 recommended Sonnet for R0538. Gate 0's own dependency analysis finds **no new architecture and no new CPU state** in this release (it computes and records; it writes no model file and no board code), so there is no ground for escalation (CLAUDE.md, Model policy; §7 below). No fallback was observed. Research only: no `src/`, `include/`, `tests/`, `tools/` change, no ADR text, nothing committed, nothing run on the board.

**Grades.** [read] = a cited text or a printed capture value. [computed] = arithmetic on [read] values by a scratch script that reuses `releases/R0537_Line_Profile/tests/host/lprof_sitting_rule.py` (`parse`, `judge`, `window_rows`, `stall`) and adds about 80 lines for the break-even and the delta components; the script lives in the session scratchpad and is **not** committed (Gate 0 writes no code); its grade is "inferred" in the protocol's sense until R0538's Gate 3 commits a tool and a second reader re-runs it. [inferred] = reasoning from [read]/[computed]. [hypothesis] = not tested.

---

## 0. Answers in one line each

| # | question | answer | grade |
|---|---|---|---|
| 1 | Can R0538 decide from R0537's captures alone? | **Yes, for the rule as Francesco ratified it.** Every input of `G`, `100/r` and `delta` is in the four committed captures; K-LP *is* the go/no-go image (K-BAR + the profile), and `r` is the OFF classes' `cpl` less `kappa`, as R0536 Q4 asked. **No new sitting is needed**; what the captures cannot give (the write side, a busy beside core, a second Capricorn boot, per-field `T`) is either excluded by Francesco's own rulings or does not bear on the decision at this margin (§2, §5) | [read] + [computed] |
| 2 | `delta` | A method pre-declared from components that each have a source in the captures (§3): boot-to-boot, the A/A half-sample, `C`'s per-window spread, the `x_d` range, `cal`, the closure error, the bin and tick grain, plus one **scale allowance** for what no capture can bound (the opaque calls, the layout lottery: 6.3 % of `T`). **Number, on the heaviest phase (*Capricorn One* t=195 s): `delta_stat` = 0.051 (linear sum; 0.028 in quadrature); `delta_total` = 0.149 with the allowance** | [computed]; the allowance [hypothesis] |
| 3 | Preliminary `G` | *Capricorn One* t=195 s (heaviest by every definition): `S` 125,938, bar `100/r` **1.306**, `G` **1.648** (g4, `x` = max; 1.656 for g1), margin 0.342 = **2.3 x `delta_total`**, 6.7 x `delta_stat`. *State of the Art* t=90 s: 1.686 against 1.254. *Workbench 1.3* t=50 s: 1.657 against 1.133 (§4) | [computed] |
| 4 | The model's limits | None of the limits the model knows moves `G` by more than the margin: the **lower bound of the break-even is exact**, any extra cost that adds less than **20,018 cycles a line (26.2 % of `T`)** to the bus line, to the beside core or to `C` leaves the heaviest phase under the bar (§5.1). `rho` near 0.89 is not a stability condition in a lockstep barrier (§5.2). The write side stays unmeasured (Q4 of R0537; `G` is not within `delta` of the bar). Cold caches and a busy beside core are the real unknowns: [hypothesis] with a break-even of x1.85 on Denise's cost | §5 |
| 5 | The decision's form | The release **computes and recommends**; **Francesco decides**, in words, at Gate 5. Recorded in the release document, the milestone file and (recommended) a short **ADR-0077** whose *method* part is ratified **before** the computation is run on the record (§6, §8) | [inferred] |
| 6 | An ADR? | **Recommended yes: ADR-0077, a decision record** (precedent ADR-0073, ADR-0060 for decision records; Manifest §6.3 for a direction change). R0533 §4.1 wrote "none (a decision record)" - that wording is ambiguous; Q3 asks (§7) | [inferred] |
| 7 | Model | **Sonnet** for Gates 1-5, one blind Gate 2 on Sonnet (R0534/R0537 precedent) | §7 |
| 8 | What the DTP research says, honestly | A go does **not** contradict DTP's finding about the cycle-exact machine; it does contradict the *economics* DTP could only estimate, because the board's Denise share (36-44 %) is larger than the host shares (26-33 %) and the measured cost of synchronisation (0.6-0.9 % of a line) is small. But **`G` is composed from serial measurements, not measured on a running parallel machine**, and that is the weakness the decision must say out loud (§9) | [read] + [inferred] |
| 9 | Questions | Q1-Q7 (§11) | |

**A statement that must come before the numbers.** The preview of R0538's formula was printed at R0537's Gate 4 (`releases/R0537_Line_Profile/docs/gate4_board_sitting.md` §9) and I have read it: **the whole of §3's method is written with the result in view**, exactly as Francesco's "L3: a" amendment was (ADR-0076 D9 annotation: "a rule change made after the data that fails the original form was seen"). The mitigation is not that the method is blind; it is (a) that each component is defined by what it measures, not by what it yields, (b) that §4.4 shows the verdict does not change under any of the alternatives I could construct, including a `delta` of 0 and a `delta` of 0.34, and (c) that the method goes to Francesco for ratification before the computation is run as the record (Q1).

---

## 1. Method, and the two families of the protocol (`docs/guides/GATE0_RESEARCH_PROTOCOL.md`)

The sources are the project's own records and captures; no hardware document is needed (R0538 adds no CPU state, no register, no mechanism). The protocol is applied to them and the record says so.

**Family A (completeness): every name was searched; every hit that matters was read.**

| searched name | where | disposition |
|---|---|---|
| `go/no-go`, `Go/No-Go`, `R0538` | `Aminds_Strategic_Roadmap_v2.1.md:306`; `SMP_SUBSTRATE_MILESTONE_STATE.md` (ledger rows R0533, R0536, R0537; `:66-79`, `:129`); `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md:328-412, 442, 519-535` and its release document `:95-112`; `releases/R0536_Barrier_Instrument/R0536_Barrier_Instrument.md:146-152`; `releases/R0537_Line_Profile/specs/line_profile.md:1117-1150`, `docs/adr/0076-line-profile-and-e-lprof.md` D10 | **read in full**: the rule (Q4), the formula (SPEC §7.2), the owner rows |
| `delta`, `G > 1 + delta`, `Q4` | the same, and `releases/R0536_Barrier_Instrument/docs/gate4_board_sitting.md` §5.3, §6, §9 (the noise floor, the declared `delta_C`, the reproducibility) | **read in full** (§3 builds on them) |
| `R-BAR-*`, `R-LPROF-*`, `E-LPROF`, `R-SMP-FP0`, `R-SMP-FLIP`, `R-DN6`, `R0510` | `SMP_SUBSTRATE_MILESTONE_STATE.md:97, 181, 185, 240, 274-275, 277, 285-321` | **read**, dispositions in §10 |
| the DTP conclusion | `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:19-60`; `releases/R0499_Architecture_Decision/docs/architecture_decision.md:895-970` (Gate B, Gate C's seven quantities); `docs/research/dtp/00_brief.md` (named by the brief, **not re-read in full**: the state file's and R0499's own statements of the result are the weighted sources, §1 Family B) | §9 |
| Manifest | v2.1 §4.4, §13.5 (`:1534-1544`), §17.2-§17.3 (`:1952-1975`), §28.3 (`:2720`) | **read** the passages cited |
| the captures | `releases/R0537_Line_Profile/tests/target/01..04-k-lp-*.log`, read through `lprof_sitting_rule.py` (the committed parser, `--preview` run on the four captures: rc 0, L1-L7 hold) | **used**; every number below marked [computed] comes from them |
| `ratio`, `96,450`, `1.507` | R0533 G0 §2.7 (the inference from R0375), R0537 gate4 §9, the captures' `ratio=` fields | **used**; checked against the captures in §1 Family B |

**Not read in full, with the reason (A-ii).** `docs/research/dtp/00_brief.md` and the R0485-R0498 releases (DTP's evidence: its conclusion is quoted by the state file and by R0499 §12; neither is a source for a number used here); `releases/R0535_Secondary_Release/docs/*` and R0534's (the release and probe of the cores; R0536's record supersedes them for the barrier and nothing in them bears on `G`); the Arm documents (no Arm claim is made: the one hardware-adjacent statement, that the A72 has no LSE, is R0536's, [read] `isar0=0x10000`); `releases/R0537_Line_Profile/docs/gate2_blind_review_1.md` and `adr_history.md` (history of a ratified ADR; its conditions are in the ADR as ratified); the 3,129-pair host harness (R0537 §4.2; a host validation of the stamps, not an input).

**Family B (source weighting): where two numbers could be set against each other.**

| claim | candidates | which governs, and why |
|---|---|---|
| the real-time line | 96,450 cycles (64.0 us x 1.507 GHz; R0533 G0 §2.7, an inference from R0375's PMU/wall pair) against what the K-LP captures show | the **measured** reading governs over the constant (R0537 G0 Family B, B-ii). Cross-check [computed]: the OFF classes' implied `ratio` = 100 x 96,450 / `cpl` is 75.7 (*Capricorn One*, t=195 s), 79.0 (*State of the Art*), 86.6 (*Workbench 1.3*) against the status lines' window `ratio` 75, 75, 84. The window `ratio` is lower by 0.7 to 4.0 points at the heaviest windows (mean difference 1.5-3.3 over a title) because it includes the profile, the shadow's ON classes and the print voids. The constant is therefore right to the accuracy of that difference (about 1-5 %), a part of which is the layout lottery's scale (§3, component 8) |
| `r` for the bar | (a) the OFF classes' implied ratio net of `kappa` (R0536 Q4, ratified; ADR-0076 D10: `S = cpl_OFF - kappa`, `r = 100 x 96,450 / S`, 76.6 for the heaviest window); (b) the window `ratio` of the status line (75), which includes the profile and the shadow | **(a) governs** (it is Francesco's R0536 Q4: "`r` is re-read in the go/no-go image"; and it is the unprofiled machine's, which is the number a shipped image would approach). (b) is the more demanding: it moves the bar from 1.306 to 1.333, and §4.4 shows it too |
| Denise's share | Frozen Reference host gprof 26.37-32.50 % (the Roadmap's `:306` estimate); the board's `D/(I+D)` 43.6 / 35.7 / 40.4 % (R0537 gate4 §5-§6) | the board figure of the scanline machine **governs** for the decision (the Roadmap itself calls the host figures "host figures, not board"); the host shares are context |
| the cost of synchronisation | R0499's [E] 40-200 ns per round trip (`architecture_decision.md:840-845`); R0536's measured 464-517 cycles (308-343 ns) and `X` 234-386 cycles a line | R0536's measurement **governs** (primary board observation; R0499's estimate was an estimate); both are small against the margin |
| the baseline `G` is measured against | (a) the scanline machine's own serial line `S` (the Roadmap: "against the single-core line time"; Francesco's Q4); (b) the Frozen Reference's board line (the acceptance unit of *Components on Cores*: "never as a host share converted") | **(a) governs the go/no-go** (the Roadmap's and Q4's words). (b) is context and is stated in §9 because (a) includes the cost the scanline design itself added (R-DN6: +17.0 % host time against the Reference, solo) |
| the DTP result | the state file's one-sentence result; R0499 §12's argument | R0499 §12 **governs** (the full argument; the state file quotes it), and what it says is narrower than the one-sentence form (§9) |

---

## 2. Can R0538 decide from R0537's captures alone? (deliverable 1)

**What R0538's formula needs** (SPEC §7.1-§7.2, `releases/R0537_Line_Profile/specs/line_profile.md:1117-1138`; ADR-0076 D10) [read], and where each is:

| input | in the captures? | where |
|---|---|---|
| `cpl_OFF`, lines, `nf` per class (A, B, 1, 3) | yes | `bar:` field of every valid window (`t >= 30 s`, `late == fields`) |
| `kappa` (the profile's own cost) | yes, from the printed counts | `[LP] cal` (`d_tot` 242, `s_tot` 189, `merge` ~2,760) and each window's `np nr nh n`: 1,169 / 1,412 / 2,521 cycles a line |
| `S = cpl_OFF - kappa`, `r`, the bar | yes | as above |
| `B-bar` (corrected, OFF classes) | yes | `lp:` field (`I`, `D'`, `P'`, `R'`, `H'`, spans) and the calibration |
| `X-bar`, `C` | yes | `bar:` ON classes (`xsv`, `nbv`, `cpl_1`); `C` pooled per title (a window's own `C` has sd 175-578) |
| `x_d` p50 / p99 / max | yes | `bar:` `xd=` (ticks of 18.5 ns) |
| the `e^g` histograms, four groupings, per window | yes | the six `[LP]` lines after every status line (`e1..e4`, `mb`, `md`) |
| used record sizes | yes | `rec=` (R-BAR-RECSIZE, closed) |

**K-LP is the go/no-go image** [read]: R0536 Q5 (ratified): "R0537 keeps its release but is built on R0536's option in the same image. R0538 decides from one sitting of that image" (`R0536_Barrier_Instrument.md:152`); K-LP is K-BAR + `AMINDS_LINE_PROFILE` (`gate4_board_sitting.md` §1: the banners read `smp-bar=on line-profile=on`). R0536 Q4 (ratified): "`r` is re-read in the go/no-go image, on the heaviest phase of the acceptance set as measured then" - so `r` is the OFF classes' ratio-equivalent *in K-LP*, net of the profile's own cost. **That is what the preview computed** (SPEC §7.2: "`r = 100 x 96,450 / S` from the same title's OFF classes and `100/r = S/96,450`"). K-LP's absolute figures are not comparable with K-BAR's (R0537 ADR-0076 Consequences: a different layout, R-LAYOUT-LOTTERY), and no comparison across images is made: the K-BAR heaviest phase (*State of the Art*, bar 1.203) is *not* the one used; the board shows the heaviest phase to be *Capricorn One*'s `$2000` phase (R-BAR-HEAVIEST, updated at R0537's Gate 4) [read].

**Is `r` "the OFF classes' ratio-equivalent there"?** Yes, with one disclosed difference [computed]: the OFF-implied ratio of the *unprofiled* line (76.6 at *Capricorn One* t=195 s) is 1.6 points above the status line's window `ratio` (75), which carries the profile, the shadow and the print voids. Following R0536 Q4 the bar is the OFF-implied one (1.306); the window-ratio one (1.333) is shown in §4.4 and clears as well.

**What the captures do not contain, and whether the decision needs it:**

| absent | needed? | reason |
|---|---|---|
| a second boot of *Capricorn One* | **no** | the machine is deterministic; the two *State of the Art* boots agree window by window to 0.5-0.7 % on `T` and 0.0031 (sd) on `G` [computed: 32 matched windows]; the decisive title's single boot is a limit (R-LPROF-POOL), not a gap; a second boot cannot move a margin of 0.34 by more than the 0.012 it moved *State of the Art* |
| per-field (not per-window) `T` | no | the governor works on fields; the model's `T` is a mean; the pooled 5-s windows have 15-17 k OFF lines each; no window of any title exceeds the bar (0 of 65, 22, 35 at g1 and g4, p50/p99/max) [read: preview]. A per-field distribution is *Components on Cores'* board measurement (Q6) |
| the write side (R-BAR-WRITESIDE) | **no, by Francesco's Q4 "no" (R0537)**: measured "only if `G` lies within `delta` of the bar". It does not (§5.3) |
| a busy beside core | not for the decision; it is the main unknown (§5.4) and the reason for the tripwire (Q6) |
| the Frozen Reference's board line on *Capricorn One*'s heavy phase | no (context only, §9) | the only reading in hand is `ratio` 95 on `r0496-bench` (DTP state file `:47-50`, R0499-OQ1), another image and another day; the current Reference has not been sat on the board for it [not verified] |
| the picture and the audio of the four K-LP boots | no | Francesco did not report on them (gate4 §1); not a `G` input; the Oracle at epsilon 0 is the correctness measure |

**Verdict [inferred]: R0538 decides from R0537's captures. A new sitting is not needed and I do not recommend one.** The one cheap addition, a second *Capricorn One* boot (same image), buys nothing at this margin (Q2).

---

## 3. delta: a pre-declared method, and the number (deliverable 2)

**What the rule says** [read]: "go iff `G >= 100/r` **and** `G > 1 + delta`", `delta` "its measurement uncertainty" (R0533 release document `:101`; SPEC §7.2 lists what `delta` collects: `kappa`'s lower-bound character, `cal`, `C`'s standard error and biases (R-BAR-SERIAL, R-BAR-SCHED), the boots' spread, `x_d`'s range, the write side if it matters). Two readings of where `delta` attaches: the rule's words put it on the second condition only; the write-side trigger ("`G` within `delta` of the bar") puts it on the first as well. **I propose the stricter, the second: `G - delta >= 100/r` and `G - delta > 1`** (Q1). Here it costs nothing.

**What kind of uncertainty this is.** The machine is deterministic (the same fields fall in the same classes in both boots: R0536 gate4 §5.3, correlation 0.975-1.000 window by window); there is **no sampling noise to average**. What remains is (i) instrument noise that the classes' schedule leaves (A/A, boot-to-boot), (ii) calibration error, (iii) biases of *known sign*, and (iv) things the instrument cannot see. Component by component:

| # | component | source in the captures | size [computed] | sign |
|---|---|---|---|---|
| 1 | boot-to-boot reproducibility | the two *State of the Art* boots, 32 matched windows, `G^4(max)`: max relative difference | **1.17 %** of `G` (sd 0.0031 in `G^4(p99)`); applied to every title | symmetric |
| 2 | A/A half-sample | `G` from class A only against class B only, same `e` histogram and `C`; the full sample's noise = half the difference; take the title's worst window | *Capricorn One* **0.0030** (max difference 0.0061 over 22 windows); *State of the Art* 0.0268 (0.054); *Workbench 1.3* 0.0064 | symmetric |
| 3 | `C` | 2 x the per-window sd of `C_1` (one window is the phase); also covers `C_3` against `C_1` | *Capricorn One* sd 455 -> 910 cycles -> **0.0194**; *State of the Art* sd 578 -> 0.0268; *Workbench 1.3* sd 175 -> 0.0088 | symmetric; `C` is biased high by >= 55 (R-BAR-SERIAL), so conservative |
| 4 | `x_d` choice | `G(x = p50) - G(x = max)` (the headline is the max) | *Capricorn One* **0.0037**; *State of the Art* 0.0584; *Workbench 1.3* 0.0457 | the headline is already the worst case; `x_d` is biased high by < 1 tick (28 cycles), conservative |
| 5 | `cal` | the spread of the bracket pair's cost in the calibration (`s_in` 76/84/85: 9 cycles) x spans a line (~5.3) | 48 cycles -> **0.0010** | symmetric |
| 6 | the class-split residual (R-LPROF-RESIDUAL) | the worst pooled OFF closure error (134 cycles a line, *State of the Art* t=180 s; +2 in the other titles); Y3's 29-48 cycles agree | 134 cycles -> **0.0029** | symmetric |
| 7 | bin and tick grain | 128-cycle bins (+-64), 18.5 ns tick (28) | 92 cycles -> **0.0020** | symmetric |
| 8 | **scale allowance for what no capture can bound** | R-LPROF-OPAQUE (the opaque calls constrain the compiler: ON code is not OFF code), R-LPROF-WARM (`kappa` is a warm-loop lower bound), the bar constant's 1-5 % (§1 Family B), and the **layout lottery** (R-LAYOUT-LOTTERY: about **6.3 % between images of one source**, "carried by branch mispredictions", [read] `SMP_SUBSTRATE_MILESTONE_STATE.md:198`): 6.3 % of `T` taken as the size of "different code around the measured code" | **0.0977** (G falls from 1.648 to 1.551) | **[hypothesis] as a size**; the signs of `kappa` and of `C`'s bias are known (below) |

**Signs, which matter more than sizes** [inferred]. If `kappa` is underestimated (the calibration is a warm lower bound), the true unprofiled `S` is *larger* and the true bus line `B` *smaller* by the same amount: `(S - e)/(T - e) > S/T` for `S > T`, so `G` is **understated**. `C` and `X` are biased high (R-BAR-SERIAL), `x_d` is biased high: understated again. The lockstep stall (§5.2) is an upper bound on any queued design. **The biases that could overstate `G` are the ones the instrument is blind to:** the write side, a cold or busy Denise core, thermal behaviour with two cores busy (§5.4).

**The pre-declared combination.**
`delta_stat = sum of components 1-7` (**linear**: they are few, small and not independent; the quadrature sum is reported beside it), `delta_total = delta_stat + component 8`. Applied on the phase the rule names. Go iff `G - delta_total >= 100/r` **and** `G - delta_total > 1`, with `G` = `S / T^g(x)` for the declared grouping and `x`.

**The number, on the heaviest phase** [computed]:

| title, phase | `G` (g4, x = max) | bar | margin | `delta_stat` linear (quadrature) | `delta_total` | `G - delta_total` | `1 + delta_total` |
|---|---|---|---|---|---|---|---|
| ***Capricorn One* t=195 s** (heaviest) | **1.648** | 1.306 | **0.342** | **0.051** (0.028) | **0.149** | **1.499** | 1.149 |
| *Capricorn One*, the 25 s phase (t = 185-200, 230) | 1.677 | 1.276 | 0.400 | 0.060 (0.031) | 0.159 | 1.518 | 1.159 |
| *State of the Art* t=90 s (both boots) | 1.686 | 1.254 | 0.432 | 0.138 (0.073) | 0.238 | 1.448 | 1.238 |
| *Workbench 1.3* t=50 s | 1.657 | 1.133 | 0.525 | 0.087 (0.051) | 0.185 | 1.472 | 1.185 |

**The margin to the bar is 6.7 x `delta_stat` and 2.3 x `delta_total` on the decisive phase.** The write-side trigger ("`G` within `delta` of the bar") does not fire at any `delta` the method yields: it would need `delta` >= 0.342.

---

## 4. The preliminary `G`, per title (deliverable 3)

### 4.1 How it is computed (SPEC §7.2, restated; the committed preview does the same)
Per valid window (`t >= 30 s`): `B-bar` = OFF classes' corrected; `X-bar` = `xsv_1/lines_1`; `C` = `cpl_1 - cpl_OFF - X-bar`, class 1, pooled per title; `x` = the window's own `x_d` (p50, p99, max; ticks x 27.907 cycles); `Stall^g(x) = (1/n_e) sum_b count_b max(0, e_b + x - C)` (underflow bin 0, overflow through its sum); `T^g = B-bar + X-bar + C + Stall^g`; `S = cpl_OFF - kappa`; `G = S/T`; bar `T <= 96,450`. The heaviest phase is chosen **by the smallest margin to the bar**, in cycles (`96,450 - T^4(max)`) and in `G` (`G - S/96,450`); both pick the same window.

### 4.2 The heaviest phase [computed]
*Capricorn One*, the `$2000` phase, **t=195 s** (boot 3, 33,696 OFF lines; window `ratio` 75): `cpl_OFF` 127,334, `S` 125,938, `B-bar` 75,521, `D-bar` 45,179. It is the smallest margin by both measures (T-margin 20,018 cycles; the next windows t=185 s: 20,251, t=190 s: 20,295, t=200 s: 22,811). It is *not* the largest `T` by chance: it is bus-bound (`B-bar` is 60 % of `S`), so Denise is almost never critical (93 % of the `e1` lines are in the underflow bin) and `Stall` = 0. `G` = `S/(B-bar + X + C)` = 125,938 / 76,432 is at the Amdahl ceiling `S/B-bar` = 1.668 less 1.2 %.

### 4.3 The allocation table (what each grouping means; `x` = max) [computed]

| title, phase | g (what is beside) | `T` | `G` | `rho` | and with the spans that stay on core 0 (`uT`) |
|---|---|---|---|---|---|
| *Capricorn One* t=195 s (`S` 125,938; bar 1.306) | g1: Denise | 76,059 | 1.656 | 0.594 | **81,308 / 1.549** |
| | g2: + Paula's output | 76,059 | 1.656 | 0.600 | 80,835 / 1.558 |
| | g3: + presentation | 76,370 | 1.649 | 0.654 | 76,775 / 1.640 |
| | **g4: + HAL host halves (everything non-bus)** | **76,432** | **1.648** | 0.661 | = T |
| *State of the Art* t=90 s (`S` 121,102; bar 1.256) | g1 | 67,303 | 1.799 | 0.862 | 67,022 / 1.807 (p99) |
| | g4 | 71,858 | 1.685 | 0.877 | = T |
| *Workbench 1.3* t=50 s (`S` 109,233; bar 1.133) | g1 | 60,460 | 1.807 | 0.732 | 67,794 / 1.611 (p99) |
| | g4 | 65,918 | 1.657 | 0.806 | = T |
| title means, g4, x = max (all valid windows) | *State of the Art* (65 windows) | 66,596 | 1.719 | 0.845 | |
| | *Capricorn One* (22) | 62,923 | 1.639 | 0.679 | |
| | *Workbench 1.3* (35) | 63,866 | 1.644 | 0.842 | |

**Which allocation is the decision about?** The Roadmap's graph (§17.3, Roadmap `:306`): "bus process -> Denise pipelined; Paula's output, the HAL-side models' host-facing halves and presentation beside them". That is **g4 or g1-with-the-rest-on-further-cores**: the *endpoint* of *Components on Cores*, not each of its releases (which are ordered "by risk to the Oracle, lowest first", `:310`, so that the first releases move presentation and the HAL halves, which alone are worth ~4-5 k cycles and clear nothing). Both ends clear in every window: g1 (k = 3 readers, cheaper `T`) and g4 (one beside core, the pessimistic lockstep endpoint with `rho` up to 0.887). The `uT` column is the honest intermediate state in which Denise has left but Paula/presentation have not: still above the bar (*Capricorn One* 1.549 against 1.306; the bar of the window-ratio form, 1.333, also clears). **Recommendation: state the decision on g4 at x = max, and print g1 and `uT` beside it** (Q5).

### 4.4 The verdict's robustness (what I tried to make it fail) [computed]
On *Capricorn One* t=195 s, `G` and its margin under each variant:

| variant | `G` | bar | `G - bar` | `G - delta_total - bar` |
|---|---|---|---|---|
| headline (g4, x = max, bar from S) | 1.648 | 1.306 | 0.342 | **0.193** |
| g1, x = max | 1.656 | 1.306 | 0.350 | 0.201 |
| `uT` of g1 (the spans left on core 0) | 1.549 | 1.306 | 0.243 | 0.094 |
| bar from the window `ratio` (75; 1.333) | 1.648 | 1.333 | 0.315 | 0.166 |
| `uT` of g1 **and** the window-ratio bar | 1.549 | 1.333 | 0.216 | 0.067 |
| x = p50 | 1.651 | 1.306 | 0.345 | 0.196 |
| `C` taken from class 3 (pooled 342.7 against 234.1) | 1.645 | 1.306 | 0.339 | 0.190 |
| `delta` = 0 | 1.648 | 1.306 | 0.342 | 0.342 |
| `delta` as large as the margin | 1.648 | 1.306 | 0.342 | 0.000 (the write-side trigger fires only here) |

The most demanding combination I can construct from the captures' own readings (`uT`, the window-ratio bar, `delta_total` with the 6.3 % allowance) still clears by 0.067. **The verdict does not depend on `delta`'s definition**; it depends on whether the unknowns of §5 add more than the margin.

---

## 5. The model's limits the decision must face (deliverable 3)

### 5.1 The exact part of the break-even [computed + inferred]
Any extra cost that adds `a` cycles a line to the bus line, to `C`, to `X`, or (uniformly or not) to the beside core's work adds **at most `a`** to `T`: the stall term satisfies `max(0, e + s + x - C) <= max(0, e + x - C) + s`. So the heaviest phase stays under the bar for **any combination of unmodelled costs that sums to less than `96,450 - 76,432 = 20,018` cycles a line (26.2 % of `T`)**; on *State of the Art* t=90 s the same bound is 24,592 (34 %), on *Workbench 1.3* t=50 s 30,532 (46 %). That is **27 x** the shadow's whole measured cost to core 0 (731-733 cycles at k = 1, 856-913 at k = 3, R0536 gate4 §5.3) and 4.2 x the 6.3 % allowance of component 8 (4,815 cycles).

The *specific* break-evens, with the histogram taken as read (an approximation where marked: the underflow bin is held at its mean, a slight underestimate of the stall, so these overstate the margin a little):
- `C` would have to rise from 234 to **20,625** cycles (x88) [exact: `C` enters `T` one for one]. `x_d` has no root below 200 k on the decisive window (`Stall` = 0 there).
- Denise's (and P/R/H's) cost on the beside core would have to rise by **+42,844 cycles = x1.85** for the mean `T` to reach the bar on *Capricorn One* t=195 s (g4) [approximate]; **+27,100 = x1.44** on *State of the Art* t=90 s (g4) [approximate; the exact lower bound is +24,592]; title-pooled, g4: *State of the Art* x1.65, *Capricorn One* x2.20, *Workbench 1.3* x1.76 for the *mean* to cross, x1.49 / x1.87 / x1.75 until the *first window* crosses.

### 5.2 `rho` near 0.9, and lines with `rho` > 1 [inferred]
R0537's reading calls the beside core's mean load `rho^4` (0.845 pooled, up to 0.887 in a *State of the Art* window) "where a decision would be weak". Four points:
1. **`rho` is a diagnostic, not the formula.** The formula integrates the stall **per line** from the `e` histogram (17,000 OFF lines a window, 128-cycle bins), so a line where Denise is late (`e` > 0: 44.8 % of *State of the Art*'s lines at g1, 62.9 % at g4) is counted as it is. The pooled window does not hide those lines; it averages their cost, which is what a mean `T` is.
2. **In a strict lockstep barrier `rho` < 1 holds by construction** (`T = E[max(B + C, Y + x)] >= mean(Y) + x`), and the line's time has **no carry-over**: both processes restart together at each barrier (Manifest §13.5/§17.3: "no cross-core wait exists inside a line"; one dependency, pipelined). A late Denise delays *that* line only. R0537's remark that "the mean stall is a lower bound" is true for a model with a decoupled queue and a carried backlog; **for the strict barrier of §17.3 the stall is exact given `e`**, and a queued design (R-DN4) can only do better [inferred; to be re-read by Gate 2].
3. **What the pooled window can hide is field-scale structure** (a burst of heavy lines inside a field). With no carry-over this does not accumulate; but the *real-time* requirement is met by the governor per field, and no capture prints per-field `T` (see §2). The per-window maximum of `T` is 76,432 (g4, max) against 96,450.
4. `g4` is deliberately pessimistic in one more respect (R-LPROF-ATTRIB): presentation and drain spans land whole in one interval, so a 20-30 k drain span on a line becomes a 20-30 k stall on that line in g4; a decoupled presentation (the frame queue ADR-0072 designs) would not stall the bus at all.

### 5.3 The write side (R-BAR-WRITESIDE) [inferred]
Francesco's R0537 Q4 "no": measured only if `G` lies within `delta` of the bar. It does not (margin 0.342, `delta_total` 0.149; the trigger would need a `delta` of 0.342). The size argument, for the record and not as a measurement: a real Denise core writes a row of 3,680 B and a collision delta of 130 B a line (R0536 gate4 §9, [read]) = about 59 MB/s at 64 us a line [computed], against a record read of 880 B a line already inside `C`; for the write side to matter, `C` would have to rise 88-fold (§5.1). **No source in the record gives the A72 cluster's L2/DRAM contention behaviour under store traffic** [not verified]; the argument is a size argument, graded [inferred]. **R-BAR-WRITESIDE stays OPEN and unmeasured; its owner becomes *Components on Cores*' first Denise-on-core release** (Q6).

### 5.4 Cold caches on a Denise core, a busy beside core, the clock (R-LPROF-COLD, -BESIDE) [hypothesis]
The `e` histograms were taken with Denise's replay running on core 0, in whatever cache state the bus process leaves; R0536's `x_d` was measured against a worker that sleeps in `wfe` between boundaries. A Denise core runs ~50-60 k cycles a line and is therefore never asleep; its own state stays on its core, its record input arrives from core 0's cache (the reading cost is inside `x_d` and `C` as the shadow measured it), its row output goes to memory the bus core never reads. Three directions, and I know the sign of none:
- *Worse:* the record's 14 cache lines arrive cold every line; the first touch of Denise's working set after a 100 k-cycle line may miss.
- *Better:* Denise no longer evicts the bus process's chip-RAM lines from core 0's 32 KiB L1D (the machine state is 1.49 MB, `sizeof(am_machine_t)`, R0533 G0, against a 1 MiB shared L2): `B-bar` was measured **with** Denise's pollution present and may fall [hypothesis].
- *Different:* thermal and power. The captures ran 29-50 C with `throttled=0x00000000` on every status line, but with sleeping workers. The margin of 26 % of cycles is smaller than one throttle step (1.5 -> 1.0 GHz is 33 % fewer cycles a microsecond) [inferred]; a second core at 85-90 % load adds heat. The `throttled` field is on every status line, so *Components on Cores'* Gate 4 will see it; nothing here can.

**The decision must carry these as unmeasured.** The break-even (x1.85 on Denise's cost, +20,018 cycles of anything) is the only honest statement about them; the tripwire (Q6) is the procedural one.

### 5.5 Paula and presentation placement [inferred]
`P` is 423-479 cycles a line; `R` 3,943-4,348; `H` 495-650 (4,449 in *Workbench 1.3*: 6.5 drain spans a line, a finding about that title's drain cadence). They are 4.4 % of *State of the Art*'s line. Where they go (with Denise, on a third core, or staying on core 0) moves `T` by their size and the stall by their lumpiness (g1 -> g4 at x = max: +3.6 k (title mean) to +4.6 k (t=90 s) cycles in *State of the Art*; +0.4 k in *Capricorn One*), and does not change the verdict: the allocation is a *Components on Cores* decision per release (Manifest §13.5; Roadmap `:310`), which this decision does not make. The machine-facing steps of the HAL models stay at the barrier on core 0 and are in `B-bar` (R-LPROF-HMODEL); the audio `on_sample` callback too (R-LPROF-AUDIO).

### 5.6 What "go" commits the project to [read + inferred]
1. **Opening *Components on Cores*** as written (Roadmap `:308-310`): one release per component, the Oracle at epsilon 0 on host **and** board, the speedup "in board units against the Frozen Reference baseline, never as a host share converted". The first Denise-on-core release is the first *measurement* of `G`; everything before it is composition.
2. **R-SMP-FLIP, inside this milestone** (ADR-0074 A-Q3 (a), ratified): flipping `AMINDS_SMP` on by default, **with core 0's FP/SIMD enable** (R-SMP-FP0), the in-image on/off measurement (R0536's handshake: 731-733 / 856-913 cycles a line) and the shipped-image benchmark Roadmap `:302` requires; rewording R-SMP-COMMENTS' three comments; Francesco's ratification.
3. **The GIC (R0539 in R0533's sequence)** only after a go (R0533 Q5, "dopo"): it is needed by R0510-B's timer, not by the barrier (R0533 §2.5).
4. **E-LPROF** passes to *Components on Cores'* Gate 0, retired when Denise's replay leaves the bus core (ADR-0076 D2.6); E-PROF's owner is already that milestone.
5. The R-DN6 attribution (Denise = 36-44 % of the line) becomes the milestone's sizing input; R-DN4 sizes the queue.
6. **It does not commit** the allocation of any component, a queue design, the Reference's retirement, or any `src/` change.

---

## 6. The decision's form (deliverable 4)

**Who.** The Roadmap makes the go/no-go the milestone's acceptance; Manifest §6.3 and the Preface keep architectural direction and release approval with Francesco; R0533 Q4 gave him the rule. **The release computes, records and recommends; Francesco decides, in his own words, at Gate 5.** The session must not read a "go" from a green computation: the recommendation is a sentence; the decision is his.

**What records it.**
1. `releases/R0538_Go_No_Go/docs/` - the computation record (the tables of §3-§5 regenerated from the committed captures by a committed tool, with its self-test and the SHA-256 of the four captures), and his words quoted verbatim in the release document at Gate 5.
2. **ADR-0077, a short decision record** (recommended, §7): D1 the method (statistic, grouping, `x`, the heaviest-phase definition, `delta`'s components, the combination), **ratified before the computation is run on the record**; D2 the result; D3 the decision slot, filled with his words; D4 the consequences by outcome, which are the annotations (ADR-0076 D2.6, ADR-0074 A-Q3 (a), ADR-0075's Register, the milestone's rows) applied at the ratification of the decision.
3. `SMP_SUBSTRATE_MILESTONE_STATE.md`: the ledger row, the acceptance paragraph, the register rows' states (§10).
4. The Roadmap is **not edited by the session** (non-normative, Francesco's): a go changes no sentence of `:306-310`; a no-go makes `:306`'s "the track stops here with an honest number" the outcome, and *Components on Cores* is removed or reworded only by him.

**After a go.** (a) R0539 = **R-SMP-FLIP** (flip default on, core 0's FP/SIMD, shipped-image benchmark: board, Francesco's sitting; R-SMP-COMMENTS); (b) the **GIC** as the next release (R0533 Q5), **renumbered** (R0533's table says R0539; identifiers are sequential, §10.1), unless Francesco defers it to *Components on Cores* because R0510-B is its only consumer (Q7); (c) the milestone's **closure audit** (the register placed for the 24 *Components on Cores* rows is already there; E-LPROF handed on); (d) Francesco's closure ("Chiudo SMP Substrate") opens *Components on Cores* at its Gate 0 with its own state file. **Is the milestone closed at the decision or after (a)-(c)?** A-Q3 (a) put R-SMP-FLIP "inside this milestone"; that contradicts closing at the decision. Q7 asks.

**After a no-go.** E-LPROF is **deleted** (the four macro invocations in `src/machine/am_bus.c`, `include/aminds/am_line_profile.h`, the HAL unit and the option together; ADR-0076 D2.6) - a code release, so **R0539 = the track-stop release** (it also restores the four amended assertions of `check_smp_barrier.sh` B1, B7, B11, B12 and `check_component_observation.sh` R16 (a), or records that they stay); K-BAR/K-SMP options stay OFF-default or are removed: Francesco's choice, a closure-audit item; the Roadmap says the track stops, so the **24 register rows placed for *Components on Cores* need new owners** (`SMP_SUBSTRATE_MILESTONE_STATE.md:155-156`: D 25, "24 for Components on Cores"), R0510-B's PARKED row too; the honest number is the record.

---

## 7. Does R0538 need an ADR? Model (deliverable 5)

**Dependency analysis (Gate Model Policy).** R0538 writes no model file, no board code, no CPU state, no cross-core mechanism; it adds a host-side computation tool in its own `tests/host/` and a record. That is the shape of R0537's Gate 4 reading, not of a new mechanism: **no escalation ground**. **Recommendation: Sonnet for Gates 1-5, one blind Gate 2 on Sonnet** (R0534's and R0537's precedent). An Opus Gate 2 is available if Francesco wants the decision's method reviewed by a stronger reader; it is an option, not a policy trigger.

**ADR.** R0533 §4.1 listed the ADR as "none (a decision record)". Precedents of decision records in `docs/adr/`: ADR-0073 (sources), ADR-0060 (sources), the Q4 "keep E-PROF" decision inside ADR-0066 A1. Arguments for an ADR here: (i) a pre-declared **method** that should be ratified before it is run (the honesty mechanism of §0); (ii) the **consequences are architectural and many** (E-LPROF, R-SMP-FLIP, the register, a milestone opening or a track stop), and an ADR is where ratified annotations are applied; (iii) the decision is permanent and the identifier sequence is. Arguments against: it decides no mechanism. **Recommendation: yes, a short ADR-0077, "the SMP Substrate go/no-go: method, result, decision"**, drafted at Gate 1 with the decision slot empty, ratified in two steps (method at Gate 2; decision at Gate 5). If Francesco prefers no ADR, the same content goes in the release document and the milestone file, and the method is still sent to him before the computation (Q3).

---

## 8. Proposed Gates for R0538

| Gate | content | model | board |
|---|---|---|---|
| 0 | this record | Sonnet | none |
| 1 | the computation's specification (statistic, grouping, `x`, phase, `delta`'s components, combination, the output tables), **ADR-0077 draft with the decision slot empty**; the tool's test plan (self-test with synthetic windows: a margin below the bar must say NO-GO, a `delta` as large as the margin must say "inconclusive"; the four captures' SHA-256) | Sonnet | none |
| 2 | blind review of the method (Sonnet; the `gate-architecture-review` agent only if Q4 says Opus); **Francesco ratifies the method** | Sonnet | none |
| 3 | the tool `releases/R0538_Go_No_Go/tests/host/go_no_go.py` (+ its self-test and a mutation run, R0537's style) - reuses nothing from `src/`; no `src/` change on a go | Sonnet | none |
| 4 | the computation on the four committed captures; the record; **no sitting** | Sonnet | none (Francesco's board role is not engaged) |
| 5 | **Francesco's decision**, verbatim; freeze; ledger; the register rows' states; the next release named by the outcome (§6) | Sonnet | none |

---

## 9. The DTP research, read honestly (deliverable: "the go/no-go must be read against it")

**What DTP concluded** [read]. "The Amiga 500's temporal structure does not contain a multicore architecture. It contains one bounded opportunity in the machine and a second on the platform, both proved exact and neither economically justified **on anything measured**" (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:19-26`); recommended **Gate B** (carry the ownership analysis forward, do not pursue multicore execution); Gate C (multicore) was refused for want of **seven measurements** (R0499 §12, `architecture_decision.md:921-945`), and "the research would recommend re-opening Gate C once those quantities are measured and the blitter's cross-core form shows a gain rather than a loss". Francesco's response was not to build a second machine but to change the granularity (Manifest v2.0/v2.1: "the Deterministic Temporal Parallelism research ... established that cycle-exact interleaving is serial by nature and admits no economically justified multicore form"; the bus process stays serial; the Blitter stays in it).

**What this milestone has measured against R0499's seven** [read unless marked]:

| R0499 quantity | now |
|---|---|
| the cross-core join's real cost on this A72 | **measured**: round trip 464-517 cycles; `X` 234 / 386 cycles a line (k = 1 / 3); `C` ~234-330 here (~497 in R0536's window set); the shadow's whole cost 0.6-0.9 % of a line |
| the worker's wake-up from `wfe` | **measured**: `x_d` p50 ~350 cycles, p99 ~1,360-1,460, max <= 4,350 in the running machine; `to=0`, `dead=0x0` on all windows |
| the late fraction (how often core 0 computes anyway) | **measured** as the fraction of lines where Denise would be critical: *State of the Art* 44.8 % (g1) / 62.9 % (g4), *Capricorn One* 4.2 / 25.9 %, *Workbench 1.3* 6.7 / 78.2 %; the stall they cost is in `T` |
| the presentation worker's drop rate | **not measured** (presentation has not been placed on a core) |
| cluster coherency when Aminds takes control | **observed**: SMPEN found set on every core (R0534/R0535); `chk=0` on 2,097,152 rounds (R0536) |
| item 2's rate (a foreign write in a pending D range) | **moot** in the scanline design: Denise reads only its record (Manifest §17.3 (a)-(d)) |
| the presentation worker's net core-0 saving after the queue copy | **not measured** (`R` is a span, 3.9-4.3 k cycles a line; the copy is not separated) |

So five of seven are answered (four measured, one moot) and two (presentation) are not. **DTP's own re-opening condition is largely met, and its condition "the blitter's cross-core form shows a gain" is moot: the Blitter stays in the bus process (Manifest v2.1).**

**Where a go would and would not agree with DTP.**
- *Agrees:* the cycle-exact machine is serial; the headroom is bounded by the bus process's share (Manifest §13.5, v2.1: "the multicore headroom is bounded by the bus process's share of the line"). The measured `G` is **below** the Amdahl ceiling for the movable share: *Capricorn One* t=195 s 1.648 against `S/B-bar` = 1.668; *State of the Art* t=90 s 1.686 against 2.04 (the ceiling counts P/R/H as movable). Nothing found exceeds what the bus process's share allows [computed].
- *Contradicts the estimate, not the finding:* DTP and the Roadmap's "1.4 x to 1.5 x" rest on **host** Denise shares (26.4-32.5 %). The board's are **43.6 / 35.7 / 40.4 %** (R0537 gate4 §6; Y1 falsified), and P/R/H are another ~4.5 %. A larger movable share, and a synchronisation cost measured at 0.6-0.9 % of a line (the shadow's whole cost to core 0), against R0533's estimate of 0.06-0.3 % per hand-off.
- *Where DTP's caution still bites, and I think it must be said in the record:* (1) **`G` is composed, not measured.** Denise's cost was measured serially on core 0 in its own cache state; the synchronisation was measured with a worker that does no Denise work; the parallel machine does not exist. The Roadmap said "measured on this Cortex-A72"; the protocol (R0533 §2.7, steps 1-4) and Francesco's acceptance of R0536/R0537 made it a composition, and I recommend the record say so in its first paragraph. The first release of *Components on Cores* is the first measurement; a go is a decision to **spend** that release, which is what DTP said the question was worth ("whether to spend a release finding out is Francesco's call"). (2) **The baseline is the scanline machine's own serial line.** R-DN6: the split design costs +17.0 % host time against the Reference, solo. Part of `G` recovers that. In board terms, if the Reference ran *Capricorn One*'s heavy phase at `ratio` 95 (the last reading, a different image and day: DTP state `:47-50`, R0499-OQ1) its line was ~101.5 k cycles; the parallel scanline machine at ~76.4 k would be ~1.33 x faster than the Reference, and ~1.26 x faster than the real-time line [computed from a stale, unverified Reference number]. That is the unit *Components on Cores* will be accepted in; it should be re-measured there, not here (Q1).

**Net.** The honest sentence for the record is: *the measured costs of synchronisation are small and the board's movable share is large, so the composed critical path clears the real-time line on every window of the acceptance set by 21 % or more; the composition rests on a serial profile, on a shadow worker and on a lockstep model, and its first test is the first Denise-on-core release.* That supports a go **with a tripwire**, not a go as a proof.

---

## 10. Register dispositions proposed (applied at the freeze, not now)

| row | proposed |
|---|---|
| **R-BAR-HEAVIEST** | CLOSED: R0538 computes `r` per title from the OFF classes (S 114,450 / 103,105 / 104,985 pooled; bar 1.187 / 1.069 / 1.088; heaviest phase *Capricorn One* t=195 s, S 125,938, bar 1.306) |
| **R-BAR-WRITESIDE** | stays OPEN, unmeasured, `G` not within `delta`; owner -> *Components on Cores* (first Denise-on-core release) on a go; on a no-go, closed unmeasured with the track |
| **R-BAR-SERIAL, -SCHED, -TICK** | consumed by `delta` (components 3, 4, 7); CLOSED with the record |
| **R-LPROF-WARM, -OPAQUE** | consumed by `delta` component 8 (a scale allowance, not a bound); stay OPEN as the instrument's limits until E-LPROF is retired |
| **R-LPROF-RESIDUAL** | consumed (component 6); CLOSED |
| **R-LPROF-POOL** | consumed (component 1, 2); CLOSED with the single-boot limit of the decisive title recorded |
| **R-LPROF-COLD, -BESIDE** | stay OPEN: unmeasurable here; owner *Components on Cores* (go) / closed unmeasured (no-go); the tripwire (Q6) is their guard |
| **R-LPROF-ATTRIB, -HMODEL, -AUDIO** | consumed (g1-g4 and `uT` bracket the convention); HMODEL/AUDIO owner -> *Components on Cores* |
| **R-LPROF-PRINT, -INLINE** | unchanged (E-LPROF's expiry, ADR-0076) |
| **E-LPROF** | go: handed to *Components on Cores'* Gate 0; no-go: deleted (R0539) |
| **R-SMP-FP0, R-SMP-FLIP, R-SMP-COMMENTS** | go: the next release (R0539); no-go: R-SMP-FLIP/FP0 closed unflipped (K-SMP stays an OFF-default option or is removed: closure audit) |
| **R-DN6** | gains the verdict's number for the attribution; owner unchanged |
| **R0510 / R0510-B** | go: stays with *Components on Cores* (and the GIC question, Q7); no-go: needs a new owner |

---

## 11. Questions for Francesco

**Q1 - The method, and what it states.** Do you ratify, before the computation is run as the record, this method: the statistic is `G` for g4 at `x` = the window's `x_d` max, on the heaviest phase defined as the 5-second window of the acceptance set with the smallest margin to the bar (*Capricorn One* t=195 s), `r` from the OFF classes net of `kappa`; `delta` = components 1-7 linearly + the 6.3 % layout-lottery allowance (component 8); **go iff `G - delta >= 100/r` and `G - delta > 1`** (your Q4 puts `delta` on the second condition only; I propose it on both); the record also prints g1, `uT`, the window-ratio bar, and, as context only, the line against the Frozen Reference's `ratio` 95 (stale). **Recommendation: yes.** Reason: the method is written with the result in view (as "L3: a" was); ratifying it first, and showing in the record that the verdict survives every variant (§4.4), is the honest mitigation, and it costs nothing at a margin of 0.342 against 0.149.

**Q2 - A new sitting?** Do you want a second *Capricorn One* boot of K-LP (or any other sitting) before the decision? **Recommendation: no.** Reason: the machine is deterministic, the second *State of the Art* boot moved `G` by at most 1.2 %, the margin is 0.342, and R0533's plan for R0538 was "no new sitting".

**Q3 - An ADR?** Does the decision get its own short ADR-0077 (method ratified at Gate 2, decision slot filled with your words at Gate 5, annotations applied at the decision)? **Recommendation: yes.** Reason: a pre-declared method to ratify, a direction change (Manifest §6.3), a decision with many ratified annotations and a permanent identifier; ADR-0073 and ADR-0060 are the precedents for decision records. The alternative (release document and milestone file only) works too and I will follow your choice.

**Q4 - The model.** Sonnet for Gates 1-5, one blind Gate 2 on Sonnet? **Recommendation: yes.** Reason: no new architecture or CPU state (the Gate Model Policy's only trigger); R0534 and R0537 ran so. Say "Opus" if you want the method reviewed by a stronger reader.

**Q5 - Which allocation is the decision about?** Do you want the go/no-go stated on g4 (everything non-bus beside the bus core, one beside core, `rho` up to 0.89) with g1 and `uT` printed beside it, as the endpoint of *Components on Cores*? **Recommendation: yes, g4.** Reason: it is the pessimistic lockstep endpoint; it clears; *Components on Cores* decides the real allocation per release, and an intermediate release that moves only presentation will not clear the bar by itself, which the record should say so nobody reads it as a failure.

**Q6 - A tripwire in the go.** If you decide "go", do you want the decision to carry a stated condition on *Components on Cores'* first Denise-on-core release: measured in board units, in an image with an in-image control, the heaviest phase (*Capricorn One* t=185-200 s) must show a line `T <= 96,450` cycles (the same bar), `throttled` = 0, and the write side and a busy core's `x_d` recorded; if it does not, the milestone returns to you? **Recommendation: yes.** Reason: `G` is composed from serial profiles and a sleeping shadow; the first Denise-on-core release is its first measurement; the break-even (x1.85 on Denise's cost, 20,018 cycles of anything) is wide but not proof, and the tripwire turns the unmeasured limits (R-BAR-WRITESIDE, R-LPROF-COLD, R-LPROF-BESIDE) into a test with a stop.

**Q7 - What follows a go, and when does the milestone close?** After a go: R0539 = R-SMP-FLIP (default on, core 0's FP/SIMD, shipped-image benchmark; A-Q3 (a) put it inside this milestone), the GIC next as R0540 (R0533 Q5) or deferred to *Components on Cores* since R0510-B is its only consumer, then the closure audit and your "Chiudo SMP Substrate"? After a no-go: R0539 = the track-stop release (E-LPROF deleted, the 24 rows re-owned)? **Recommendation: on a go, R0539 = R-SMP-FLIP, then the GIC (R0540) only if you want R0510-B's timer before *Components on Cores*, then the closure audit; the milestone closes after them, not at the decision. On a no-go, R0539 = the track-stop release.** Reason: A-Q3 (a) is ratified; closing at the decision would contradict it; the GIC has no consumer but R0510-B.

---

## 12. What could not be verified

1. **A second reader has not re-run the scratch computations** (§3-§5): `G`, the bar, `T^g` and the margins reproduce R0537's committed preview exactly (1.648 / 76,432 / 20,018 for the decisive window); the `delta` components, the break-even and the robustness table are mine, in a scratchpad script not committed (Gate 0 writes no code). Their first independent check is Gate 3's tool and Gate 2.
2. **Break-even on the beside core's cost is approximate** (the underflow bin held at its mean; the exact lower bound is the 20,018 cycles). The underflow sum field is the sum of `|e|` (SPEC §2.5, `eu_s`); I read it so and the mean `e` of the underflow bin came out negative and consistent (*Capricorn One* t=195 s: 93 % of lines, mean -32 k) [read in the spec, computed].
3. **The 6.3 % layout lottery as the size of the "unknown code-around-the-measurement" effect is a scale, not a measurement** (component 8): no capture compares a profiled with an unprofiled build of the same layout; none can (the profile is compile-time).
4. **No measurement of a running parallel machine, of a busy beside core, of Denise's cold-cache cost, of the write side, of the A72 L2 under store traffic, or of the clock under two busy cores exists** (and no source in the record gives the L2 latency; I made no claim from memory).
5. **The Frozen Reference's board line on *Capricorn One*'s heavy phase is stale** (`ratio` 95 on `r0496-bench`, DTP state `:47-50`); the current Reference's has not been taken on the board. The 1.33 x is context.
6. **`docs/research/dtp/00_brief.md` and R0485-R0498 were not re-read**; the DTP result is taken from the state file and R0499 §12, which are its own statements.
7. **The strict-barrier reading of §17.3** (no carry-over; stall exact given `e`) is my reading of Manifest §13.5/§17.3 and of the committed formula, [inferred]; it is the first thing Gate 2 should test.
8. **The pictures and the audio of the four K-LP boots** were not reported (R0537 gate4 §1); this record assumes the machine's output is unaffected by the profile (LT11: hash stream ON = OFF over 46,800 barriers [read, R0537 gate4 §2]).
9. **R-UART-RX-DAMAGE** is neither reproduced nor refuted by the captures (R0537 gate4 §2); a damaged tail would have been dropped by L7; none was.
