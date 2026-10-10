# ADR-0077 (R0538) — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on **Sonnet 5.5** (Francesco's Q4), blind, on 2026-10-10 against Gate 1 at `2e5cffe8`. Recorded verbatim (the reviewer has no Write tool). It includes an independent recomputation of every number from the four captures.

---

**Gate 2 Architecture Review (blind, Sonnet): R0538 Go/No-Go, ADR-0077 and `specs/go_no_go_computation.md`**

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), as Francesco's Q4 of 2026-10-10 set. No Fable or Opus substitution was made and no fallback was observed. I checked the tree at `2e5cffe8`. The Gate 1 commit touched only the release folder.

**Verdict: PASS WITH CONDITIONS.** This is a recommendation for Francesco, not a gate-pass. I found no BLOCKING defect, and the method is sound.

## 1. Independent recomputation

I wrote my own script in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r/` (`recompute.py`, `be.py`, `v.py`, `cw.py`, `inv.py`). It uses R0537's `parse` and `judge` for reading the logs. Everything else is re-implemented from SPEC 2.1–2.6 and R0537 SPEC 7.2: κ, S, B̄, the stall, T, G and all eight components.

- **Preconditions.** The four capture hashes and both harness hashes (`lprof_sitting_rule.py`, `check_log_grammar.sh`) equal SPEC 1. L1–L7 hold on all four boots. The harness `--selftest` passes 7 cases.
- **Window counts.** There are 122 valid windows: 65 *State of the Art* (32 + 33), 22 *Capricorn One*, 35 *Workbench 1.3*. I also checked the 19 excluded *Capricorn One* windows (`late != fields`). Their cpl_OFF are all at or below 108,012, against the decisive window's 127,334, so none could be heavier.
- **Over the bar.** 0 of 122 windows exceed 96,450 at g4, x = max.
- **My G and T agree with the harness's own `window_rows`** to all digits.

| item | stated | mine | verdict |
|---|---|---|---|
| H (smallest cycle margin) | *Capricorn One* t=195 | same; G-margin selector agrees; window-`ratio`-bar selector agrees; the next four margins are 20,250.8 / 20,294.6 / 22,811.2 / 24,591.8 | ✓ |
| S, T⁴(max), G | 125,938.1 / 76,431.5 / 1.6477 | 125,938.12 / 76,431.54 / 1.647725 | ✓ |
| bar S/96,450, r | 1.3057, r = 76.59 | 1.305735 | ✓ |
| g1 G, uT G | 1.6558 / 1.5489 | 1.65579 / 1.54891 | ✓ |
| c1 boot-to-boot | 0.01930 (ρ 1.171 %, 32 matched windows) | 0.01930 | ✓ |
| c2 A/A half-sample | 0.00301 | 0.00301 | ✓ |
| c3 C spread | 0.01939 (σ 455.1 pop; 0.01984 with sample sd) | 0.01939 / 0.01984 | ✓ |
| c4 x_d p50 vs max | 0.00369 | 0.003691 | ✓ |
| c5 cal | 0.00118 (spans 6.061) | 0.00118 | ✓ |
| c6 closure residual | 0.00288 (133.7, *State of the Art* boot 1, t=180) | 0.00288 | ✓ |
| c7 grain | 0.00198 | 0.00198 | ✓ |
| c8 6.3 % allowance | 0.09765 (4,815 cycles) | 0.09765 | ✓ |
| δ_stat / quadrature / δ | 0.05142 / 0.02801 / 0.14907 | 0.05142 / 0.02801 / 0.14907 | ✓ |
| G − δ | 1.4986 | 1.4986; margins 0.1929 on the first condition and 0.4986 on the second; the rule gives GO | ✓ |
| other titles' heaviest windows (per-title margin selector) | — | *State of the Art* t=90 G 1.6853 vs 1.2556; *Workbench 1.3* t=30 G 1.6464 vs 1.1291 | see M3 |
| slack | 20,018.5 = 26.19 % of T | same | ✓ |
| C break-even | 20,625 (×88.1) | 20,624.8 | ✓ |
| beside-core break-even | 42,844 (×1.85) | 42,844 (×1.8496) | ✓ |
| T(8192) | 76,804 | 76,803.6 | ✓ |
| V0–V4, V6–V9 | as SPEC 4 | all match | ✓ |
| V5 (x = p50) | G 1.6513; G − bar 0.3456; last column 0.1965 | **1.6514; 0.3457; 0.1966** (the harness's own `window_rows` gives 1.651416) | ✗ see C3 |

**Components 1–7 and component 8 are honestly sized.**
- Components 1–7 are measured quantities. They are defined by what they measure, and the conversion `dG` is applied consistently. The conservative choices (the largest closure error of the whole set, the full calibration spread rather than half, one window-wide maximum x_d on every line) all lean against GO.
- Component 8 is 65 % of δ and is a size taken by analogy. R0460 measured 6.3 % between two images of one source, with the mechanism UNDETERMINED by its own rule (`ADR-0072:241`). The ADR labels it "a hypothesis as a size", which is accurate. As a scale for "the shipped image is a different layout" it is fair, because the pass condition is T ≤ 96,450 in absolute cycles.
- The Denise-side unknowns (cold core, busy neighbour) are better bounded by the ×1.85 break-even than by the 6.3 %. The ADR gives both.

## 2. Is D1 the method Francesco approved at Q1? (item 1)

Yes. I compared every clause against the Release Document's Q1 record (`R0538_Go_No_Go.md` lines 61–69) and G0 3 and 11:

| clause | Q1 as recorded | ADR-0077 D1 |
|---|---|---|
| statistic | G, g4, x = x_d max | same |
| heaviest phase | smallest margin to the bar | same, in cycles (selector choice flagged as A-Q1 (ii)) |
| r | OFF classes net of κ | same |
| δ | components 1–7 linear + 6.3 % | same, and each component matches the G0 3 table |
| rule | G−δ ≥ 100/r and G−δ > 1 | same, equality semantics as stated |
| printed beside | g1, uT, window-ratio bar, Reference line as context | same |

The ADR is careful about ratification. Status, Context 6 and Alternative 2 describe Q1 as approval of the method, not of the text and not of the decision. D6 is empty, and I found no pre-filled decision anywhere.

**The additions are flagged:** the INCONCLUSIVE flag (D3), the selector-disagreement report (D1.3), and the two conventions on components 3 and 5 (population sd; the window's own span count). A-Q1 asks him about all three.

**Additions not flagged**, all procedural and low-risk. They should be added to the A-Q1 list so nothing reaches the official run unseen (see C4):
- the preconditions that stop the computation (hash mismatch, L1–L7, window predicate, *State of the Art* needing two boots) (D1.1);
- the V0–V9 variants and break-evens printed in the report. These are covered in spirit by Q1's reason clause, but they are not on his printed list;
- the tie-break rule (smaller t, then earlier capture);
- D4's gloss that the in-image control is "the same image's serial or barrier-off line", and the added clause "`throttled` = 0 on every status line of the window". Both are fair readings but they are interpretations of his Q6.

## 3. Is the model valid? (item 3)

I read the model as sound and conservative for a strict barrier. Manifest §17.3 and Erratum E1 say barrier N+1 merges Denise(N)'s publications. So Denise(N−1) overlaps bus(N), and Denise cannot spill past that barrier.

- **Formula.** The line time is the longer of two chains: bus side B + C + X, and Denise side x_d + Y(N−1). The ADR's stall term max(0, e + x_d − C) is exact for a strict barrier given the joint histogram e = Y(N−1) − B(N). R0537 recorded that histogram per line, so the correlation is kept.
- **Conservative choices.** It subtracts only C, not C + X_post, so it overstates the stall slightly. It applies the window-wide maximum x_d to every line. The underflow bin counted as 0 is exact for x ≤ 8,192. The linearity bound max(0, e+s+x−C) ≤ max(0, e+x−C)+s makes the 20,018-cycle break-even a true bound for any additive unmodelled cost.
- **ρ near 0.9.** Correct as a diagnostic, not a stability condition, in a lockstep barrier. There is no queue carry-over across lines, and a queued design (R-DN4) can only do better. G0 5.2 asked Gate 2 to test exactly this reading, and I confirm it.
- **Decisive window.** In *Capricorn One* t=195 the stall is only 372 cycles of 76,432. 93 % of lines are in the underflow bin. G is essentially Amdahl, S/(B̄+X+C), so the answer barely depends on the stall model. What matters is whether B̄, X and C survive in the real parallel run.
- **Small term omitted.** The return latency when core 0 must wait for Denise's completion flag, about half the 464–517-cycle round trip, is not in x_d. In the worst case that is about +150 cycles on average (≈230 on the ~63 % of *State of the Art* lines with a stall). That is far inside the 20k slack and inside component 7 and the allowance. The ADR should say so (m5).
- **Unmeasured items.** The write side, cold or busy Denise core, the clock under two busy cores, and the L2 under store traffic are carried honestly as unmeasured. The ADR's size argument for the write side (about 59 MB/s; C would need to rise ×88) is graded [inferred], not sourced. R-PROBE-L2CTL is carried.
- **Per-field exposure.** The tripwire's open statistic (m1) and the means-only basis (C2) cover this: per-field T is not in the captures.

## 4. DTP (item 4)

The reading is honest.
- **No contradiction with the finding.** The ADR separates DTP's finding about the cycle-exact machine from the economics DTP could only estimate. Manifest v2.0/v2.1 already restate DTP that way. A go contradicts the estimate, not the finding (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:26-29`).
- **G is composed.** This is stated four times: Context 4, SPEC S1, the Release Document, and the closing sentence. It is not a measurement on a parallel machine.
- **Baseline.** It is the scanline machine's own serial line, and the Reference line (ratio 95) is context only and stale.
- **Two overstatements remain:**
  - "Five of DTP's seven answered" counts "late fraction" as measured. R0499's quantity was how often Core 0 computes anyway (worker late). The ADR substitutes "fraction of lines where Denise would be critical", which is analogous, not the same. Grade it [inferred].
  - The ADR omits DTP's second re-opening condition (the Blitter's cross-core form shows a gain). G0 9 states it as moot because the Blitter stays in the bus process; the ADR should too.

## 5. Tripwire and Amends (item 5)

- **Tripwire.** D4 is faithful to Q6. It is executable in image, control, bar (T ≤ 96,450), `throttled`, the recorded write side and busy-core x_d, and stop ("returns to Francesco"), but not fully in statistic. D4 itself leaves "which statistic of T over the phase" open, and also leaves "the milestone" read as *Components on Cores* to that release's Gate 1. That is acceptable because it is named, and it has owner and trigger (R-GNG-TRIPWIRE). The ADR should add that the tripwire's bar is absolute cycles, while *Components on Cores'* Roadmap acceptance is a speedup against the Frozen Reference. They differ and the tripwire does not replace the acceptance.
- **Amends list.** It is nearly complete: R0533 Q4 and Q5, ADR-0076 D2.6, D10 and E-LPROF, ADR-0074 A-Q3, R0510-B, R-DN6, the milestone acceptance paragraph, and the CLAUDE.md staleness. Two items should be added (m2):
  - **R0537 Q4**, the write-side trigger. D3 turns it into "decision waits for Francesco" and the register moves R-BAR-WRITESIDE's owner.
  - **R0536 Q4's premise.** It said the heaviest phase "today is *State of the Art*'s steady state, bar about 1.20". The data say *Capricorn One*, bar 1.306.
- **Decision slot.** D6 is empty. ✓

## 6. Tool specification (item 6)

- **Parser reuse.** The harness is imported by `importlib` with a hash check and under `python3 -I -B`, not re-implemented. ✓
- **Catching a wrong verdict.** ST1 (boundary ±1 ulp), ST4 (clear NO-GO), ST5 (second condition binds), ST6 (whole-pipeline boundary bisect) and ST7 (flag) catch wrong verdicts. I checked ST4, ST5 and ST9's numbers by hand and they behave as stated. The ST9 disagreement example genuinely disagrees.
- **Mutation count.** The spec lists **17** mutants (18 if "δ removed from either condition" counts as two), not 16. The brief and commit message say 16, and the spec states no number.
- **Mutation coverage gaps.** There are no mutants for the INCONCLUSIVE comparison, or for components 2, 4, 5, 6 and 7. ST10's closed forms probably kill them, but the claim "kills every mutant" should list them.

## BLOCKING

None.

I considered the wrong pointer in C1 as BLOCKING under the "citation not carrying its claim" class. I did not, because the claim (96,450 = 64.0 µs × 1.507 GHz, supported to 1–5 % by the captures) is true and findable, and the error cannot mislead the decision. It must be fixed before A-Q1.

## CONDITIONS (apply before A-Q1 and the official run)

- **C1. Citation.** ADR D1.4 and SPEC 2.3 cite "R0533 G0 2.4" for the 96,450 / 1.507 GHz inference. R0533's §2.4 is FPU/SIMD enable. The inference is at R0533 `gate0_research.md` §2.7 (lines ~342–345); R0537's G0 line 50 cites "§2.7" correctly. Also, R0533's sequence table puts the R0538 row at `:443`, not `:442` (`:442` is R0537's row).
- **C2. Overstated sentence.** ADR Consequences' "honest sentence" says the line clears "by 21 % or more". The smallest margin is 20,018 / 96,450 = 20.76 %, so "21 % or more" is false. The ADR's own bracket says so. Write "at least 20.8 % of the line (26.2 % of T)". Also say that R0533 §2.7 step 4 (median and p95 per phase, plus the heavy phase's worst field) cannot be met from these captures, which hold 5-second window means only. The ADR should name this as a departure, with the field-level exposure given to the tripwire.
- **C3. Numbers.** SPEC 4's V5 row is G 1.6513, G − bar 0.3456, last column 0.1965. It should be 1.6514, 0.3457, 0.1966. As written, Gate 3's 5e-5 parity check would fail on a correct tool. Also fix ADR D1.8 (iii): the chosen population sd reproduces Gate 0's 0.0194. It is the alternative sample sd that differs, by 0.0005. Reconcile the mutant count with the list.
- **C4. A-Q1 completeness.** Add the unflagged procedural additions of section 2 (preconditions, printed variants, tie-break, the D4 control and throttled glosses) to A-Q1's list. State plainly in D1.5 that δ includes a non-statistical allowance (65 % of its value) and so goes beyond R0533 Q4's "measurement uncertainty". Make the Status line's "D1–D5" and A-Q1's "D1–D5 and D7" agree.
- **C5. DTP wording.** Apply the two DTP wording changes of section 4 to Context 5.

## MINOR NOTES

- **M1.** ADR Context 2 quotes Q4's "ratio at its reading". Literally that is the status-line field (bar 1.3333). The ADR uses the OFF-implied bar 1.3057, which is 0.028 less demanding. This was approved at Q1 and V3/V4 print it, so no verdict risk. Say it in D1.4 so it is not read as the literal Q4.
- **M2.** Also print the verdict of R0533 Q4 as received (δ on the second condition only) in R6. In the boundary zone G−b ∈ [0, δ) the two rules differ, and the INCONCLUSIVE flag is where that shows.
- **M3.** SPEC R9 "per-title heaviest windows" does not name its selector. Gate 0's table uses *Workbench 1.3* t=50 (heaviest by S). The margin selector gives t=30. Specify one, otherwise the tool's R9 will not match Gate 0's table.
- **M4.** Cite the live R-LAYOUT-LOTTERY row (`PLATFORM_INPUT_MILESTONE_STATE.md:128`) and ADR-0072:241 for the 6.3 %, not `SMP_SUBSTRATE_MILESTONE_STATE.md:199`, which says "RE-HOMED".
- **M5.** Register: R-LPROF-HMODEL/AUDIO, R-DN6 and R-LPROF-PRINT/INLINE have no stated no-go disposition. G0 12 item 1's "second reader at Gate 2" moved to Gate 4. This is named in the Release Document and SPEC 8. This Gate 2 supplies the independent recomputation above, which may be cited in D6's "second reader" field.
- **M6.** ADR-0077's "Alternatives" does not weigh a multi-window "phase" mean against the single 5-second window. The single window is the stricter, so nothing changes.
- **M7.** The ADR D3 sentence "the decision waits... or a no-go as it stands" softens R0537 Q4's "measured when within δ". It is harmless because the measurement needs Francesco's board sitting, but name R0537 Q4 in Amends (see §5).

## What I did not verify
- I did not re-open every `file:line` in the ADR. I spot-checked about 35 and all carried their claims except C1. Roadmap `:296/:302/:306/:308-310`, R0533 `:101/:102`, R0536 `:152`, ADR-0076 `:90/:146/:148-150/:208`, milestone `:66-79/:130/:150/:155-156/:182/:199/:241/:275-278/:300`, and DTP `:26-29/:47-50` were all correct.
- I did not re-derive the harness's L3 closure logic, only its outputs.
- I did not read R0537 `gate4_board_sitting.md` §9 or R0536's `gate4_board_sitting.md`.
- I did not re-read the whole of R0499 beyond §12.
- I used R0537's parser for reading logs. A defect in `parse` itself would not be independent of my recomputation. It is shielded by the harness's L1–L7 and the cross-check of my G and T against `window_rows`.

Files reviewed:
- `/home/francesco/projects/Aminds/releases/R0538_Go_No_Go/docs/adr_0077.md`
- `/home/francesco/projects/Aminds/releases/R0538_Go_No_Go/specs/go_no_go_computation.md`
- `/home/francesco/projects/Aminds/releases/R0538_Go_No_Go/R0538_Go_No_Go.md`
- `/home/francesco/projects/Aminds/releases/R0538_Go_No_Go/docs/gate0_research.md`
