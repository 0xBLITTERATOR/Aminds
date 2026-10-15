# R0544 Gate 0 research - the next correct step of *Components on Cores*

**Model and effort, stated as the settings show them** (CLAUDE.md, No Magic): this Gate was written on **Sonnet 5.5** (`claude-sonnet-5-5`), the Gate 0 default, as the invoking session set it. `.claude/settings.json` carries no `model`, `fallbackModel` or `effortLevel` key (it holds `permissions` only); `~/.claude/settings.json` carries `modelSettings` for one model other than this one (`effortLevel: high`) and none for Sonnet. The effort in force is therefore **not configured by any file I can read** and I do not claim one. No fallback was observed.

**Date** 2026-10-14. **Base** `main` at `6058ccc7`. **What this document is:** research only, run beside R0543's board sitting. No `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt`, `reference/`, `docs/adr/`, Manifest or Roadmap change; nothing committed, pushed or tagged; nothing run on the board; the branch `r0543-gate3` and `releases/R0543_*` were not opened. Every number below is read from a committed record (or a capture it versions) or computed from such numbers by the arithmetic shown; **I ran no build and took no new measurement**, so there is no scratch directory (`/home/francesco/projects/r0544-g0-scratch/` was not needed and does not exist).

Grades: **[read]** a passage quoted and grepped (`docs/sources/verify_quotes.sh`, 98 checks); **[computed]** arithmetic on [read] figures, shown; **[inferred]** my conclusion from [read]/[computed]; **[unverified]** stated as such. "G0 n" is a section of this file. "R40" = `releases/R0540_Cores_Allocation/`, "R42" = `releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md`.

## 0. The short version

1. **The milestone's acceptance is two sentences, and the evidence says what each needs.** "The Oracle passes on host and board; the speedup is measured in board units against the Frozen Reference baseline" [read, Roadmap `:310`]. Both are *measurement* obligations; neither asks for another placement. "Allocation is an implementation decision per release ... decided from the Reference's profiles and the barrier cost" [read]: a placement is justified by those, not by the list of candidates.
2. **(a) A further placement buys at most about 5 % of core 0's line, and no title's `ratio`.** After Denise, core 0 holds the bus process (`B̄` 75.5 k of `T_P` about 80.6 k on the heaviest phase: 94 %), presentation 3.9-4.3 k, Paula's output 0.4-0.5 k, the HAL halves 0.5-0.65 k (4.4 k on *Workbench 1.3*, "a drain cadence") [read, G0 3]. Moving **all three** gives R0538's g4 `T` 76.4 k (`G` 1.648); presentation alone about -4.1 k. The bus process "stays: serial by nature" [read]. The governor holds a faster machine at `ratio` 100, so no placement can move a title from "paced" to "faster": "neither `ratio` nor cycles per field can exceed the bar" [read, R40 G0 `:60`]. If R0543's prediction holds, nothing is below real time on the three titles (G0 3.4).
3. **The write side gives no reason to place presentation beside Denise.** ADR-0079 D1.5 made it conditional: "presentation beside Denise if the 3,680-byte rows are costly to bring back" [read]. Sitting (c) read them: core 0's merge wait `mw` is 0 per window (182 / 174 in the two `t=200` windows, 19,047 / 19,295 ticks, 0.35 ms in a 5 s window, 7e-5), the wrap wait `ww` 2,224-4,035 ticks a window (1.5e-5), `l1d` per line on core 0 is **lower** with the cores (153.8-158.3 against 199.7-206.4), core 1 is busy 46.7-47.2 k of a 96.45 k line (49 %) [read, computed, G0 3.3]. The condition is not met.
4. **(b) The acceptance can be read without a new placement, and what it reads is a floor, not a large number.** From R40: *Capricorn One*'s heavy phase R 95.75 (exact), so a paced F gives a **floor of 100 / 95.75 = 1.044**; *State of the Art* R exact in 3 of 31 windows (99-101), floor about 1.00; *Workbench 1.3* R paced in 35 of 35, **no speedup figure** [read, computed, G0 4.1]. This is the rule Francesco ratified (A-Q3 (a)). The figure the Roadmap's other milestone asks for, "the machine's capacity above real time, unpaced", is in *State of the Art*'s text [read], not in this one's.
5. **Two things the acceptance needs that nobody has done:** (i) a **board** Oracle reading with cores on the *Capricorn One* and *Workbench 1.3* titles (the board hash with cores, sitting (b), was *State of the Art* alone, 3,141-3,168 fields; ADR-0079 D11 (b) names that title only) (G0 4.2); (ii) **E-PRES-FULL's expiry**, which ADR-0079 D10 reads as "by the milestone's closure" (G0 5.1). Both are small. Neither needs `src/`.
6. **(c) The other candidates** (R0510-B, G-GIC, R-SMP-PREFETCH) are each Francesco's, and none has a trigger that fired (G0 5.2-5.4). R0510-B is the only one that is a *reason* for placing presentation (the picture flip by a core polling the counter, no GIC), and it is a fidelity-of-experience release, not a speed one.
7. **Recommendation (not a decision): option (b).** R0544 = **the milestone's acceptance reading and closure audit**: ADR-0083 (the closing reading's rules, E-PRES-FULL's disposition, the Oracle's board coverage), **no `src/` change**, one short sitting of Francesco's (two hash boots on the other two titles; optionally fresh `R` boots), then the closure audit as the proposal he decides. Sonnet for Gates 0-5; Fable only for a named finding (G0 8). If he prefers (a), it is two releases of the R0541/R0542 size with Gates 2-3 on Opus.
8. **Dependence on R0543.** Written assuming R0543 merges (tier 1, or tier 2 he accepts, and no adverse report on picture or sound). If it does not, **R0544 as recommended does not start**: the shipped image would not be the cores image, and the first duty is the finding (G0 7).

## 1. Protocol applied (GATE0_RESEARCH_PROTOCOL: completeness; source weighting)

**Family A - completeness.** The searches run, and what each returned:

| search | where | result |
|---|---|---|
| the milestone's objective, acceptance, ledger and every register row whose owner or trigger names this milestone, its closure, a placement, "presentation", "GIC", "prefetch" or "default" | `COMPONENTS_ON_CORES_MILESTONE_STATE.md` (read: header, tripwire, objective, acceptance, ledger rows R0540-R0543, the register's row names, and in full the rows G-GIC, R-PRES-FULL, R-PRES-CORES, R-SMP-PREFETCH, R-IC-SERIAL, R0510 and the R0542/R0543 rows) | G0 5, 6 |
| the Roadmap's text for the milestone and its neighbours | `Aminds_Strategic_Roadmap_v2.1.md` §9B (Independent Components, SMP Substrate, Components on Cores, SIMD Paths, State of the Art) | G0 2 |
| `pres_inline` (R-PRES-FULL's trigger) on every capture the project holds of the shipped and cores images | `releases/R0540*/tests/target/0{2,3,6}-*.log`, `releases/R0542*/tests/target/sitting_c/*.log` (grepped) | G0 5.1 |
| the Reference baseline's rule output and the K windows' rule output | `releases/R0540*/tests/target/sitting_rule.out`, `releases/R0542*/tests/target/sitting_c/rule_c.out` (read in part: all three titles' tables; K windows t=5 to t=85 of *State of the Art* and the eight heavy ones) | G0 3, 4 |
| every board hash comparison with the title it ran on | R0522 (Bubble Bobble, 17,702 fields), R0542 (b) (*State of the Art*, 3,141-3,168 fields); ADR-0079 D11 (b) | G0 4.2 |
| R0540 G0 section 2-3 (the profile tables and the candidates' marginal gain), R0540 Gate 4 section 4 | read | G0 3 |
| ADR-0079 D1, D7, D8, D9, D10, D11; ADR-0080 D3.6; ADR-0081 D14/(xlix); ADR-0082 D5-D9, D12, D7 (the prediction); ADR-0072 Q4 | read at the sections named | G0 3-6 |
| Manifest §13.5, §7.3, §17.8, the v2.1 revision entry | read | G0 2, 3, 6 |

**Not read, with reason:** R0543's `docs/gate0_research.md`, specification and Gate 2 review in full (read at ADR-0082 and the Release Document's result; the task said to leave R0543's files untouched and its branch unopened; I read `main`'s committed copies only); R0537's and R0538's own documents (their numbers are read through R40 G0 section 2, which cites them); the Cortex-A72 TRM and DDI 0487 (this Gate states no new hardware mechanism); R0510's release document in full (the register row and ADR-0077/0079's annotations carry its decision); the board (not touched).

**Family B - weighting.** Hardware facts would be the Authorized Technical Ground Truth (Manifest §4.3.1); this Gate needs none. Project measurements (R0540, R0542 Gate 4) are weighed as *measurements of this board with the firmware Francesco stated*, never as architecture; K's windows are a *separate image with an instrument*, not the shipped one. Where a figure is **computed** from two images (K's `T_P` and the Reference's `T_R`), it is labelled so and never offered as D7.5's reading. The Manifest's order (§7.3): Historical Fidelity, Architectural Correctness, then Performance; above all, scanline determinism (§4.4).

## 2. Where the milestone stands

**Objective and acceptance** [read]: *"Allocation is an implementation decision per release (Manifest §13.5), decided from the Reference's profiles and the barrier cost. Acceptance: the Oracle passes on host and board; the speedup is measured in board units against the Frozen Reference baseline — never as a host share converted."* The Independent Components text, one section above, says what was already done to the candidates: "this milestone detaches what remains and hardens all four as worker candidates" [read]. A candidate is not an obligation.

**The ledger** (state file): R0540 FROZEN (allocation; the Reference baseline: today's machine at about 0.80 of the Reference's speed where both are exact); R0541 FROZEN (the host half; the Oracle at epsilon = 0 on the three titles with cores); R0542 FROZEN (the board half; sitting (b) PASS, sitting (c) PASS, **R-GNG-TRIPWIRE MET, CLOSED**; `T_P` 77,609-80,625 against the bar 96,450); R0543 Gate 3 done, **waiting for the sitting**: image C (cores on in the shipped image) against the image before the flip, pre-declared prediction "F reads `ratio` 100 ... in every window of H on the three titles" [read, ADR-0082 D7].

**What R0543 explicitly leaves to this release's slot:** "The milestone's closing speedup sitting against the Reference (ADR-0081 (xlix): "named, not decided")" is Excluded; "this sitting produces C captures on the three titles that a later closing sitting could reuse with R0540's R captures, if you then want that"; "I will not claim a Reference-based speedup from this sitting." [read, R0543 Release Document]. ADR-0079 D11 lists "the milestone's closing speedup sitting against D7's denominators" as **"Named, not decided"** [read]. R0544 is where it is decided.

## 3. Option (a): a further placement

### 3.1 What is left on core 0, and what each piece would give

All [read] from R40 G0 sections 2-3 (the board profile of R0537 and the model of R0538) unless marked.

| piece | board cost a line | gain if it leaves core 0 | note |
|---|---|---|---|
| the bus process (68000, Copper, Blitter, DMA, drive, CIAs) | 59-75 k (`B̄` 75,521 at the heaviest phase, `t` = 195) | none | "serial by nature" (Manifest 13.5: the headroom "is bounded by the bus process's share of the line") |
| presentation (`on_line`, `on_frame`, the log's drain) | 3.9-4.3 k (4,126 / 3,943 / 4,348 on the three titles) | about 4.1 k (g2 -> g3: 80,835 -> 76,775) | the log's push stays on core 0 by ADR-0080 D3.6 ("lent only to `bus_pres_push_row`'s copy, on core 0"); a placement needs the log's release/acquire words (R-PRES-CORES) and a new inventory for ADR-0072 R16-R19 |
| Paula's output | 0.4-0.5 k | about 0.5 k | "not worth a core for 0.4 % of a line" |
| HAL halves' host-facing steps | 0.5-0.65 k; **4.4 k on *Workbench 1.3*** ("a drain cadence, not a model cost") | about 0.3 k (g3 -> g4) | R-IC-PORTCORE, R-IC-DISKCORE need an ADR that changes an observation |

The measured heavy-phase line with Denise on core 1 is `T_P` 80,525-80,625 (six windows; 77,609 / 77,619 at `t=200`) [read, R42 3.1]. R0538's model for "Denise alone" is `uT` 81,308 (g1); g4 (everything beside moved) is 76,432; the difference, 4,876, is presentation 3,943 + Paula's output 479 + HAL halves 650 on this title (4,872) [computed]. The measured `T_P` (80.53-80.62 k) is 0.7 k below the g1 prediction, 0.9 %: **the model's accounting holds to within 1 %**, so the table is not a guess. Moving presentation: 80.55 -> about 76.5 k (-4.1 k, -5.1 %); moving all three: about 75.7 k (80.55 - 4.87) [computed], which is the order of g4's 76.4 k; `G` = 127.3 / 76.4 = 1.67 against the 1.58 reached (127.3 / 80.55) [computed].

### 3.2 The barrier, and core 1's room

The barrier "is not the limit (80-120 cycles a worker)" [read, ADR-0079 D1.4]: three more workers' steps would be 0.1-0.4 % of `T_P` [computed]. Core 1's replay is 46.7-47.2 k busy cycles of a 96.45 k line (48.9 %) [read, computed]; presentation beside it makes about 51.2 k (53.1 %), with Paula's output and the HAL halves about 52.4 k (54.3 %) [computed]. **Room is not the constraint.** The cost of a placement is the design and the proofs, not cycles (G0 3.5).

### 3.3 What sitting (c)'s write side shows

ADR-0079 D1.5 made the next placement depend on "R0541's write-side reading (presentation beside Denise if the 3,680-byte rows are costly to bring back)" [read]. R42 3.2 [read]: "the merge wait `mw` 0 per window (182 / 174 in the `t=200` windows, 19,047 / 19,295 ticks)"; "the wrap wait `ww` 108-111 counted per window with 2,224 to 4,035 ticks"; "`l1d` per line 153.8 to 158.3 on P against 199.7 to 206.4 on S"; `lag` 0/0, `fq` 0/0. At 54,000 ticks a millisecond, 19,047 ticks is 0.353 ms in a 5 s window (7.1e-5); 4,035 ticks, 0.075 ms (1.5e-5) [computed]. The rows do not cost core 0 anything measurable, and core 0 sees *fewer* L1D events. **The condition ADR-0079 attached to presentation-beside-Denise is not met by the data**; the other reading of "costly" (the rows crossing twice) does not arise while the log's push stays on core 0.

### 3.4 Is anything below real time after R0543, and what would a placement change?

The governor makes the `ratio` a ceiling at 100 [read]. R0543's prediction is that F reads 100 in every window of H on the three titles, with the margin stated: the saving needed to reach 97,424 (`ratio` 99) is "23.2 %, 19.2 % and 10.1 %" of the serial line on *Capricorn One*, *State of the Art*, *Workbench 1.3*, against 36.7 % read at the heavy phase [read, ADR-0082 D7]. My additional reading of the committed K windows:

| title | evidence | margin to `T` 96,450 |
|---|---|---|
| *Capricorn One*, `t=185-200` | `T_P` 77,609-80,625 (eight windows, two boots) | at least 15,825 (16.4 %); the layout lottery (6.3 %) is 5.1 k on 80.55 k, so about a third of the margin [computed] |
| *State of the Art*, valid K windows (`late == fields`) | `t=55` 71,258; `t=80` 72,051; `t=85` 71,116; `t=90` 68,018 (K boot 3, 8 of 37 windows valid) | about 24-28 k. The other 29 windows are paced (K alternates S and P intervals) and their `T_P` (72-95 k, often at the 95,232 bin) includes the governor's wait [inferred, R40 G0 `:60` (b)], not capacity |
| *Workbench 1.3* | **no K measurement**; today's `ratio` 89-94 (`T_F` 102.6-108.4 k); R0537 puts Denise at 40.4 % of the line | needs 10.1 % saving; Denise's share alone is four times that [inferred], so the margin is large but it is **not measured with cores on the board** until R0543's sitting |

[read for the table's inputs; margins computed]. If tonight's sitting reads tier 1, **no title is below real time** and a placement has nothing to move. If it reads a shortfall, the windows that fall short tell which piece matters: presentation is 4.1 k everywhere, the HAL drain is 4.4 k only on *Workbench*, so a *Workbench* shortfall points at the drain cadence (an easy knob, not a placement) before any core.

### 3.5 What a placement would cost in work

Presentation on a core is **architecture** (Manifest §6.3; the milestone's own standing rule: "each is an ADR with a blind Gate 2 and Francesco's ratification before code"), and it touches ratified text: ADR-0072's R16-R19 (the sink invocations, the drain's call sites, the log's writers by object, the driver's reads), E-PRES-FULL and Q4 ("on cores it would be a wait, which §17.3 forbids, so *Components on Cores* must replace it" [read]), R-PRES-CORES, R-PRES-INSTR-CORES, C-PRES-MIX, R-IP1; the framebuffer writes and the audio sink become another core's; the Oracle (frames, audio exact) and a sitting must show it. The Denise placement took **two releases** (R0541 host, R0542 board) and several register rows closed or opened per release; presentation is smaller than Denise but is the component whose sinks touch the HAL, the framebuffer and the audio device. [inferred] A comparable plan is a host half and a board half again. **Escalation for (a): Gates 2-3 on Opus** (new cross-core mechanism, as R0541/R0542 did).

### 3.6 Reading of (a)

By Manifest §7.3 Performance is third, after Historical Fidelity and Architectural Correctness, and the Smallest Correct Change (§6.5) is the standing rule. (a) buys a margin on a metric the governor already caps, at the price of two releases and a ratified text reopened. **Weighed with the evidence, (a) is not the next step.** It becomes the next step on one of five triggers (G0 6.3): a title below `ratio` 100 with cores (tier 2/3 at R0543 or a later title), margin eaten by a future cost, E-PRES-FULL's replacement chosen over retention, R0510-B wanted, or a Workbench drain shortfall that the cadence knob does not cure.

## 4. Option (b): the acceptance sitting and the closure audit

### 4.1 The speedup reading, from what exists

D7's rules [read]: `("R paced: no speedup")`; `("F paced: floor")`; both exact: `ratio_F / ratio_R`. R40's rule output [read] gives the Reference's side. After R0543 the F side is "paced, `ratio` 100" (prediction), so the table of what the reading *will* print, if the prediction holds, is:

| title | R windows (R40) | F (R0543, predicted) | printed |
|---|---|---|---|
| *Capricorn One* `t=185-200` | R exact, `ratio` 95, 95, 95, 98 (mean 95.75) | paced, 100 | **floor 100 / 95.75 = 1.044** [computed] |
| *State of the Art* | R exact in 3 of 31 (`t=90, 100, 105`: 101, 99, 100); paced elsewhere | paced, 100 | floors 0.99, 1.01, 1.00 in 3 windows; "R paced: no speedup" in 28 |
| *Workbench 1.3* | R paced in 35 of 35 | paced, 100 | "no speedup figure: R paced in every common window" |

So the milestone's speedup, read by the ratified rule, is **at most 1.04 on one phase of one title, about 1.00 on three windows of another, nothing on the third**. That is not a defect of the machine: it is what a pacing governor does to a Reference that already ran near real time on the board. R40 Gate 4 said so in advance: "the bar is stricter than the Reference's own heavy-phase speed: a machine that meets it runs the heavy phase faster than the Reference did on this card, by 100 / 95.75 = 1.044" [read]. The closing sitting therefore *confirms* real time on the set and reports floors; it does not produce a "×1.5".

> **[rev 1.1 annotation, 2026-10-15 (Gate 2 attempt 1, C2): the sentence above says "at most"; the direction is wrong. A floor is an "at least": with `ratio_C` held at 100 by the governor, 1.044 = 100 / 95.75 is a floor of the Capricorn One heavy phase (C is at or above 100, so the speedup is at least 1.044), and the figure is not an upper bound. The sentence is left as written at Gate 0; ADR-0083 D1.3 and the Italian page say "at least". Likewise "about 1.00 on three windows" are floors 0.990, 1.010, 1.000, of which the first means neither speedup nor slowdown is established.]**

What can be said in cycles, without the rule and **labelled as a different thing**: the K image's `T_P` (80.5 k, class P of an instrumented image) against the Reference's `T_R` from `ratio` 95 (101,526, a window of the unmodified Reference image, two images, two days): 101,526 / 80,550 = **1.26** (1.27 at `t=200`: 98,418 / 77,614) [computed]. Two images, instrument in one, the layout lottery in both: it is a context line, never the milestone's figure (ADR-0079 D7.5's reasons stand).

**The alternative that gives a figure on every title** is the unpaced harness (A-Q3 (c), "the only option that gives a speedup on every title" [read]); Francesco chose (a). The Roadmap's own *State of the Art* milestone asks for "the machine's capacity above real time, unpaced" [read]; (c) is therefore a question for that milestone, which is a reason not to re-open it here.

**Reuse or reboot.** R0540's six captures are versioned (`tests/target/01..06-*.log`, V5 confirmed, the Reference image's "two builds in two fresh directories are byte-identical"); R0543's sitting will give C captures on the same three titles, same `t` clocks. R0543 says a later closing sitting "could reuse with R0540's R captures" [read]. A reading from the two sets is **zero extra boots**, at the price that R and C are two sittings, three days apart (R0460's 6.3 % layout lottery is not cancelled either way, D7.5). Fresh boots (R F F R R F style, three R boots, C boots again) would cancel board drift but give a floor that is a floor anyway. [inferred] Since only R's side carries information (F is paced), the only drift that matters is R's, and R's `late == fields` windows are exact capacity readings whenever they were taken. **Recommend reuse, with fresh R boots offered if Francesco wants the pair in one sitting.**

### 4.2 The Oracle on the board

Manifest §17.8: "On the board" the comparison is made "through a per-field hash stream over the UART, at a stated cost"; "No release ships against the acceptance set without it" [read]. The acceptance set is "*State of the Art* (Spaceballs, 1992), *Capricorn One*, *Workbench 1.3*" [read]. What the board has compared with cores on: *State of the Art* only, "The H and W boots ran *State of the Art* (Spaceballs)", `PASS over n fields` with n = 3,141-3,168, 12,610 `[BF]` lines equal [read, R42]. Earlier, R0522 compared Bubble Bobble over 17,702 fields without cores. ADR-0079 D11 (b) (ratified) names the correctness sitting as *State of the Art*, "two cold boots to 3,000 fields" [read]. **On the host the Oracle ran at epsilon = 0 with cores on all three titles** (R0541, state file ledger; re-run on the host at R0543 Gate 4, ADR-0082 D8). So the Roadmap's "on host and board" is met on the host for three titles and on the board for one, with the cores image H (not the shipped C: "No board-vs-host hash for C" [read, ADR-0082 D8]; H's cores code is instruction-identical to C's, R0543 G0).

The gap is real and small: the hash image is built per diskette (`set(AMINDS_DISK_IMAGE "Wb13_1.adf")` is the default; the diskette is a configure-time name [read]), so H for *Capricorn One* and for *Workbench 1.3* is a **build recipe, not a `src/` change**, and the compare tool takes the ROM and the ADF. What it adds is three-quarters of a minute of capture per boot. The steps of those titles are short (`max_step_cck` 180-182, about one line [read, R40 G0 section 2]), so the long-step path stays *State of the Art*'s (R-W-STEPS) - recorded, not claimed. **The capture covers the first 3,100 fields (about a minute) of each title, not the heavy phase** (the UART's pace; R-UART-RX-DAMAGE): the sitting says what the window of the title was.

### 4.3 The closure audit: rows this milestone must dispose of

"Closure" is Francesco's ("Chiudo ..."); the audit is the proposal, as at R0532 and R0539. From the state file's register [read], the rows whose owner or trigger names this milestone and that have a **closure-time obligation** or a trigger the evidence now answers:

| row | state now | proposal at closure |
|---|---|---|
| **E-PRES-FULL / R-PRES-FULL** | "expires at *Components on Cores*", read "by the milestone's closure" (ADR-0079 D10, Q10); `pres_inline=0` on every capture of the shipped and cores images; peak 199-200 rows / 706 samples against 512 / 4,096 | **must be decided** (G0 5.1) |
| **R0510-B** (Francesco's, 2026-10-02: "wait for presentation on another core") | PARKED; ADR-0079 D8.3: "waits for presentation on a core, which can flip by polling `CNTPCT_EL0` without a GIC" | stays his; presentation is not placed (G0 5.2) |
| **G-GIC** | "Stays OPEN, trigger-only (ADR-0079 D8: no GIC, no HAL-half placement unless a trigger fires)"; "none of the first does" need an interrupt | re-home trigger-only to the next milestone that unmasks an interrupt (G0 5.3) |
| **R-SMP-PREFETCH** | "Offered, not scheduled"; "It is scheduled only if the tripwire reads `T` above about 90 k, or Francesco asks." Trigger not met (`T_P` 80.6 k) | ask once; recommend not scheduling (G0 5.4) |
| **R-FQ-BOARD** | re-homed trigger-only by ADR-0082 D9: triggers "a title or harness with a step of 255 lines or more", a change of the shipped depth, "a `FATAL ... wait=fq`" | stays trigger-only; carries to the next milestone |
| **R-PRES-CORES, R-PRES-INSTR-CORES, R-IC-PORTCORE, R-IC-DISKCORE, R-IC-DISKSTOP, R-IC-SERIAL, R-PA6, C-PRES-MIX, R-IP1** | "stay (presentation not placed)"; owners name this milestone | re-home by the audit (owner: the release that places presentation / the HAL halves), as SMP Substrate's audit re-homed rows |
| **R-DN6** (the board does not hold 100 % in play; R0518's +17.0 % host time, first board attribution at R0537) | open | **can be annotated by the sitting** if tier 1: the shipped image holds `ratio` 100 on the set; whether the row closes is his |
| **R-FLIP-L1D** | "whoever next reads the `pmu:` `l1d` field records it" | R0543's reading, if it records it; else R0544's |
| **R-MUT-RUNNERS-STALE, R-CORES-STALEDIR, R-C-OUTPUT** | opened by ADR-0082 | R-MUT-RUNNERS-STALE closes at R0543's freeze; R-C-OUTPUT (no board check of C's pixels or sound) stays: the Oracle on the board (G0 4.2) runs on H, not C |
| the register's other rows (the Reference's residual rows, the disk, input and Paula rows, the SMP Substrate rows) | owners and triggers stand | listed with their owners in the audit, none opened or closed by R0544 |

## 5. Option (c): the other candidates, each with its evidence

### 5.1 E-PRES-FULL: a closure obligation, not a speed question

ADR-0072 Q4: a full log is drained inline, a named expiring exception; "on cores it would be a wait, which §17.3 forbids, so *Components on Cores* must replace it" [read]. ADR-0079 D10 read the expiry "by the milestone's closure" [read]. What the evidence says: `pres_inline=0` on the shipped-image captures of *State of the Art* (peak 199 rows / 706 samples), *Workbench 1.3* (peak 1 / 3) and on the K captures of *Capricorn One* (2 / 3) and *State of the Art* (200 / 706) [read]; capacity is 512 rows and 4,096 samples (ADR-0072 D5), so the acceptance set uses 39 % of the rows. The only input that overflows is R0522's frozen 585-line test (ADR-0072 Alternatives 3). With presentation staying on core 0 the inline drain is **core 0 calling its own sinks**, not a wait on another core, so Q4's premise ("on cores it would be a wait") does not apply until presentation is placed. Two honest readings:
- **retain**: amend the expiry to "stands while presentation runs on the bus core; any placement of presentation off core 0 replaces it first" (ADR-0083 amends ADR-0072 Q4 text by annotation). [My recommendation: it is the smallest change and says what is true.]
- **replace** now: a terminal-failure form (rejected for the host by ADR-0072 Alternative 3: it would stop a long blit that runs today) or a wait form; either is a code release for a path no capture has reached.

This is a *ratified reading of Francesco's* (Q4 and A-Q1 (xviii)); the session proposes, he decides.

### 5.2 R0510-B (the flip timing)

His 2026-10-02 decision: "wait for presentation on another core (*Components on Cores*)" [read]; ADR-0079 D8.3: it "can flip by polling `CNTPCT_EL0` without a GIC" [read]. The R0510-B sitting found the top band worse, tearing, the picture 0.77 s behind the music, and named two structural causes (an in-loop poll misses the vsync by up to a field because a step can last 14 ms; the firmware's vsync tag returns >= 1.5 ms after the sync) [read, state file]. A presentation worker on its own core has no step to wait for, which is the one mechanism that removes the first cause. [inferred] **R0510-B is the only reason in the register to place presentation, and it is not a speed reason**: it is the experience of the picture. It would be its own release with its own board sitting (the picture is what Francesco sees), after or with the placement; the Oracle is unaffected if the flip does not change the rows. The session cannot judge whether he wants it now; it is a question (Q6).

### 5.3 G-GIC

ADR-0079 D8.1: the GIC "is not built unless a placement needs an interrupt; none of the first does." [read]. R0510-B can use the counter (D8.3), so even it needs no GIC. Trigger-only; carry out of the milestone.

### 5.4 R-SMP-PREFETCH

Francesco's Q5 was "facoltativa" (state file). ADR-0079 D9.1: "It is scheduled only if the tripwire reads `T` above about 90 k, or Francesco asks." The tripwire read 80.6 k: not met [read]. Two further facts: the L2 prefetch distance matters for the *write side* (rows and records through the L2), and the write side was read at no cost (G0 3.3); and a lower `T` cannot raise a `ratio` the governor already holds at 100. The first step would be a write-back probe (a trapped EL2 write is "a boot hang with no output" [read, ADR-0079 D9.1]). [inferred] There is nothing for it to improve on the acceptance set. Offer once more at closure and recommend not scheduling; the row stays trigger-only for a title below 100.

### 5.5 What else the evidence points to

- **The Workbench drain cadence (4.4 k a line)** is the one place where a piece larger than 1 k that is not Denise sits on core 0 ("a drain cadence, not a model cost"). If Workbench falls short at R0543 it is a *cadence* question (how often the log drains), HAL-side, tuned without a core. Not a placement.
- **No evidence points to a fourth core.** Cores 2 and 3 idle (ADR-0079 D1.3); with the bus process the limit, extra cores buy nothing the governor lets the board show.
- **The speed-up that remains is inside the bus process** (75.5 k of 80.6 k). Manifest v2.1 (revision entry) says the bus process's internal work "may be reordered by a release the Oracle passes". That is the *Optimisation* kind of work, not *Components on Cores*', and the Roadmap's *SIMD Paths* milestone sits there. Stated, not proposed.

## 6. Weighing and recommendation

### 6.1 The three options against the milestone's own words

| | acceptance served | cost | moves a title paced -> faster | needs |
|---|---|---|---|---|
| **(a)** presentation (and/or Paula, HAL) on a core | none of the two sentences directly; margin; replaces E-PRES-FULL; enables R0510-B | two releases (host half, board half), ADR + ratified text reopened, Gates 2-3 Opus | **no** (governor); at most -5 % of `T` | an ADR and a sitting per half |
| **(b)** acceptance reading + closure audit | **both**: speedup floors in board units; Oracle on the board for the set; closes E-PRES-FULL, R-DN6, rows | one short release, no `src/`, one small sitting | not applicable: it measures | ADR-0083, the reading script, two H builds |
| **(c)** R0510-B / prefetch / GIC alone | none | R0510-B needs (a); prefetch a probe and a comparison; GIC an ADR and a source ruling | no | Francesco's want |

### 6.2 Recommendation (not a decision)

**Option (b).** Reasons: (1) it is the only option that answers the milestone's acceptance as written; (2) the data say a further placement has no effect on what the board can show and a ceiling of 5 %; (3) it is the smallest correct change (§6.5) and spends the least of the one resource only Francesco has (board time); (4) it does not foreclose (a): if he wants R0510-B or E-PRES-FULL replaced, (a) opens as R0545 on the evidence of (b), and the audit names the five triggers. **The point I put against my own recommendation:** closing now means *Components on Cores* closes with presentation and the HAL halves on core 0 although the Roadmap text lists them as candidates; that is allowed by §13.5 and the Roadmap's "Allocation is an implementation decision per release", but it is his to accept (Q1), and R0510-B (his own decision of 2026-10-02) then stays parked into the next milestone.

### 6.3 The five triggers that would make (a) the next step

1. a title below `ratio` 100 with cores (R0543 tier 2/3, or a later title);
2. the heavy-phase margin eaten (`T_P` near 90 k, ADR-0079 D9.1's number, R-CORES-INSTR/NOLTO's trigger);
3. Francesco chooses to **replace** E-PRES-FULL rather than retain it;
4. Francesco wants R0510-B;
5. a Workbench shortfall the drain cadence does not cure.

## 7. How R0544 depends on R0543's outcome

| R0543's sitting reads | main | R0544 |
|---|---|---|
| **tier 1**, he reports picture and sound as usual | cores ON by default | proceeds as recommended; the C captures are its F inputs; the sitting's `ratio_F` is the F side of G0 4.1 |
| **tier 2, he accepts**, picture and sound as usual | merged | proceeds; the closure audit must carry R0543's tier-2 reason (an effect short in a unit, or an adverse unit in R0539's band) as a recorded row; if the shortfall is in windows presentation or the drain would cover (3.4), trigger 1 of 6.3 has fired and (a) enters the question |
| **tier 2, he does not accept**, or **tier 3**, or a stop (`FATAL`, hang, V7 difference) | stays OFF; the branch is evidence | **does not start as recommended.** The shipped image is not the cores image, so there is no C to read against the Reference. The first release is the finding (`gate-deep-investigation` for the named finding, per R0543 Q6 and Q12); a placement enters only if the finding says a piece of core 0's line is the cause (3.4) |
| **an adverse report on picture or sound** | stays OFF (ADR-0082 D3 / (xxi): a STOP, not a tier) | not a performance question at all: the host Oracle at epsilon = 0 and V7 passed, so the likely class is the one R-C-OUTPUT names (no board check of C's output); the first release is **a board Oracle for the shipped image** (a C hash instrument), which Francesco declined for R0543 (Q7) because H's cores code is C's; his adverse report would be the new fact |
| **the sitting not held yet** | R0543 on its branch | this Gate stands; Gates 1-5 wait |

R0544's own files depend on R0543 only in two inputs: the C captures (G0 4.1) and the amended frozen text of ADR-0082's merge. Nothing here edits R0543.

## 8. Scope, ADR, gates, escalation (for the recommended option)

**Smallest correct scope.** (1) **ADR-0083**, short: the closing reading's rules (which captures: R0540's R set plus R0543's C set, or fresh; the printed forms of D7.5; the K cycles line labelled context; the supplementary statements), E-PRES-FULL's disposition (annotation of ADR-0072 Q4/Alternatives 3, ADR-0079 D10), the Oracle's board coverage for the set (the other two titles' hash boots, or the SOTA-only reading accepted), the closure audit's form. (2) **A reading script** (a rule script with a second reader and `--selftest`, as R0540's and R0543's): it takes an R set and a C set and prints the D7.5 table. (3) **Build recipes** for H on *Capricorn One* and on *Workbench 1.3* (`build_bench_images.sh`-style; no `src/`). (4) **A run sheet** (Italian) for the two hash boots (and fresh R boots only if wanted). (5) **The closure audit** (the proposal) and the register dispositions of 4.3. **No `src/`, `include/`, `reference/`, Manifest or Roadmap change.** The Roadmap line "the speedup is measured in board units" is not edited: it is read, and the reading is ADR-0083's.

**Gates.** 0 (this); 1 specification + ADR-0083 draft; 2 blind review (ADR-0083 reopens a ratified reading, ADR-0072 Q4: a real Gate 2); 3 the script, recipes, run sheet; 4 Francesco's sitting (his alone, CLAUDE.md) and the reading; 5 freeze with the audit.

**Escalation decision (rule 13, recorded once).** For the recommended scope: **no escalation, Sonnet for Gates 0-5**. Reason: no new architecture, no new CPU state, no `src/`; the work is a reading rule, a script of a form seen twice (R0540, R0543), a recipe and a ratified-text annotation. Fable only for a **named** Gate 4 finding (a hash difference on the new titles). The blind Gate 2 on Sonnet is a recorded deviation from the `gate-architecture-review` agent's Opus default, as at R0539 and R0543, unless he asks otherwise. **If he chooses (a): Gates 2 and 3 on Opus** (a new cross-core mechanism and reopened ADR-0072), Gates 0, 1, 4, 5 on Sonnet, as R0542.

**What the recommended R0544 does not do:** place a component; build a GIC; schedule the prefetch measurement; edit R0510-B; write a speedup larger than the rule prints; touch the Reference.

## 9. What this Gate does not know

- **R0543's result.** Everything in G0 3.4 and 4.1 is conditional on the prediction. The numbers for *Workbench 1.3* with cores on the board do not exist until tonight.
- **That the K windows represent the shipped image.** They are K's (instrumented, alternating S and P); C's `ratio` is what the sitting reads.
- **How long a hash boot of *Capricorn One* and *Workbench 1.3* takes to 3,100 fields** (the H image's pace on those titles is unmeasured; ADR-0081 sat *State of the Art* at 50 fields a second as a precedent from R0522) [unverified]. The run sheet would state the stop as a count of lines, as ADR-0081 did.
- **Whether the R0540 captures can be reused as the R side** under his reading of "a sitting": a question (Q3), not a fact.
- **Whether `Wb13_1.adf`'s hash boot reaches a state the exporter and the board agree on to 3,100 fields** (R0522's compare worked on Bubble Bobble; *Workbench 1.3* on the board with the hash has not been done) [unverified]; a stop with a finding if not.
