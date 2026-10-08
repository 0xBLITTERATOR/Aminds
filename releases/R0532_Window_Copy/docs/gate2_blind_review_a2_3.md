# ADR-0072 Amendment A2 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (recorded rule-14 deviation, as attempts 1–2), blind, on 2026-10-08 against revision 3 at `65ff272c`. Recorded verbatim below (the reviewer has no Write tool).

---

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This is a recorded rule-14 deviation from the Sonnet default, as in attempts 1 and 2. I could not observe the effort setting. The review was blind: I made no edits and no commits, and used no Write tool. I created one scratch tree, `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/review_a2r3/`, and left it in place.

**Incident.** A small Python probe of mine imported `a64.py`, and the import wrote `releases/R0532_Window_Copy/docs/a2_prototypes/__pycache__/` (two `.pyc` files, timestamped 16:15:39 today). The tree was clean at session start, so I removed exactly those two files and that directory. `git status` is clean again. I touched nothing else outside my scratch tree.

# R0532: blind Gate 2 of ADR-0072 Amendment A2, attempt 3 (revision 3 at `65ff272c`)

## Verdict: **FAIL**, two blocking findings (a recommendation for Francesco, not a gate-pass)

- **What revision 3 fixed:**
  - It closes attempt 2's specific hole. Attempt 2's probe g = +1.5 is now a priced shortfall (f = 2.96).
  - The rule is falsifiable.
  - The `pts()` algebra is right, and τ = 0.5 is honestly derived.
  - N2, N3, N4, N5, N6 and the minor notes are applied.
- **What still fails:**
  - **B1.** A shortfall I designed slips past the rule: a layout-state cost that shows up as extra instructions rather than mispredicts. It goes through a channel revision 3 opened by following attempt 2's own "better" advice.
  - **B2.** Revision 3's fix of N1 brings in a new false statement about `logs/r0528_P1.log`. It sits in a closing clause and in Q6, and it leaves that clause undetermined.
- **Re-attempt scope:** r3 §6 (*Definitions*, P1/P3, Parts 1, 2 and 4, *Closing*), A2 Context 4, Consequences, Register, Amends 3(c), Q5 and Q6.

## What I verified myself

| claim | how | result |
|---|---|---|
| code and ratified texts unchanged | `git diff --stat 445d0968 HEAD -- src include tests tools CMakeLists.txt reference`; `git diff --stat 526eeaae 65ff272c -- docs/adr …/specs/window_copy.md` | both empty ✓ |
| revision 3's scope claim | `git diff -U0` hunk list | spec: §1.2 (one bullet), §5 R row, §6, the tables. A2: the sections its table names ✓ |
| `iii.patch` (N5) | `sha256sum`; `git archive HEAD` into my scratch, `git apply --check` then apply `iii.patch`, then `ii16.patch`; separately `bench.patch` over a fresh `iii` tree | sha256 `ce0d88d6…5e18` = r3 §5 ✓. All clean ✓. `iii.patch` differs from rev 2 by the comment line only. Patched `guest.c:844` reads "…begun before everything the stage does…" and no "r0528 tree" text remains in `src/` ✓ |
| `a64.py` | `python3 -I a64.py --selftest` and with `-O` | nine forms raise and `cmp … lsl #2` is accepted, rc 0, in both modes ✓. No `assert` left |
| `a64.py`'s new `memaddr` raise | called `memaddr` directly on `'[x1], x2'`, `'x1'`, `'[x1, #8]!junk'`, with and without `-O` | `ValueError` all six times ✓. The selftest itself never reaches this path (minor m1) |
| the "3" | `releases/R0460_Image_Layout_Policy/docs/sources/a72_trm_r0p3_fetch_unit.txt:10` | "delivers up to three instructions per cycle to the instruction decode unit" ✓. The extract ends at the "Instruction decode" heading, so no decode or retire width is in the repo, as r3 says ✓ |
| "3-issue" wording | `pmu_instrument.md:170`, `:236`; `0057:130` | ✓ |
| R0460 figures | `gate4_sitting_result.md:16` (IPC 1.909–2.036), `:52-55` (L1D), `:60-63` (bill), `:62` ("under half") | ✓ |
| `ratio`'s definition | `src/hal/rpi4/guest.c:1094-1099` | per window, rounded to an integer percent, `100·d_cck/(CCK_HZ·d_t)` ✓ |
| τ inputs | extracted `t`/`ratio` from `logs/r0532_A1.log` and `logs/r0528_P2.log` | 33 common `t`. t = 65–120 identical in both (78, 77, 77, 76, 75, 74, 90, 74, 74, 75, 75, 75). One difference over t ≥ 65 (t = 145: 75/74), so 1/21 = 0.05 ✓. Recorded at `gate4_board_sitting_partA.md:22` ✓ |
| worked numbers | recomputed by hand | g_f 4.463, g_c 6.900, band 3.96–7.40; IPC 1.91/2.04/2.16 give 7.26/6.75/6.35; H1 f 5.46 (72.8 M); +1.5 gives f 2.96 (39.5 M); H2 s 2.10 (28.0 M); every table row ✓. Rev 2 band edges 1.2 and 5.3 correspond to IPC 10.7 and 2.55 ✓ |
| N1 citations | `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:87`, `:345`; `window_copy.md:245`, `:246` | carry; clause quoted verbatim ✓. But see B2 |
| N3 | `tools/board_compare.sh:20-22`, `:35-41`; `docs/adr/0070-…:137-140` | carry ✓. Nuance in m4 |
| N4 | `R0531 gate4_board_sitting.md:17`; `window_copy.md:220`, `:242-243` | carry ✓ |
| N6 | `main.c:620, 2914, 2929, 2936, 3324, 3880, 3910`; grep of `[PMU]` in `src/hal/rpi4/*.c` | all carry. `print_pmu_reading` is called once (`:2936`), inside the bring-up stages; the other `[PMU]` prints are under `AM_ENGINE_PROFILE` ✓ |
| live register row | `PLATFORM_INPUT_MILESTONE_STATE.md:128` | "the ~6.3 % image-level variance stands … stays OPEN …", owner Platform Output, triggers as A2 paraphrases them ✓ |
| governor | `main.c:1220-1228`, `:1332-1367` | busy-waits only to an absolute deadline anchored at `gov_prime`. A run cumulatively behind real time never waits in the steady state, so no window is capped (minor m6) |

## What is genuinely new; ADR count

Nothing architectural is new in revision 3. It changes only the pass rule and the descriptions. Attempt 2's count stands: **no new ADR number; ADR-0072 A2 plus in-place annotation of ADR-0057 (D2.2, D6.0)**. None of my findings changes that.

## B1-r: what is now right

- **Falsifiable.** The prediction comes from the sitting's own counters, with a physical floor, a tolerance and a priced gap in both directions.
- **`pts(S)` is right.** `ratio` is per window: machine time over wall time, ×100 (`guest.c:1094-1099`). At a fixed clock (V requires `throttled=0x0`), wall time ∝ `cyc`. So ratio(K) = R_C·Y_C/Y_K, and g = R_C·S/(Y_C − S) with S = Y_C − Y_K.
  - Using means instead of per-window values introduces a Jensen bias. Over the 12 windows above (74–90), I estimate it at about 0.5 % of g (≈0.03 point) [inferred]. Negligible.
- **The new validity clause is sound.** It requires g from `ratio` and g from `cyc` to agree within τ.
  - The integer rounding of `ratio` varies across windows, because ratio moves from 74 to 90.
  - The error on a 12-window mean difference is therefore about 0.12 standard deviations, well inside 0.5 [inferred].
- **τ = 0.5 is honest and conservative.**
  - Every number checks against the logs.
  - The operative argument is not "a 12-window mean resolves 0.08". It is that identical integers in all 12 windows, across ratios from 74 to 90, bound the run-to-run shift to about 0.2 (one-sided 95 %) [inferred, my arithmetic].
- **The "3" is honestly marked.** It is a fetch statement, marked [read]; its use as a retire ceiling is marked [inferred]; and the absence of a retire width is stated.
- **"Fetch ≤ 3 a cycle" is a valid ceiling on sustained IPC.** Every retired instruction was delivered by fetch.
- **Overlap: is the fetch ceiling a safe floor on the *saving*?** Only if the removed instructions form a serial phase. If the out-of-order core overlaps them with surrounding work, they cost less than ΔI/3. The document does not discuss this (C1).
  - **For the copy, overlap errs safely.** It makes the true saving smaller than ΔI/3, which pushes toward a priced shortfall or Gate 3, never toward an excuse.
  - **The copy's overlap is small.** It consists of four long isolated loops, about 11 k instructions a call, and overlap is bounded per call by the out-of-order window [inferred; that size is not in the repo].
  - **For instructions that are not the copy, it is unsafe.** That is B1.
- **Hypotheticals at the worked values, rule as written (mine):**
  - **Shortfall, g = +3.0:** f = 1.46, so attribution needs M ≥ 19.5 × 10⁶ mispredicts.
    - M = +12 × 10⁶: b10 = 0.90, b20 = 1.80. Undetermined, so back to Gate 3 ✓.
    - M = +25 × 10⁶: b10 = 1.88. Attributed; R-PRES-COPY stays open ✓.
  - **Surplus, g = +8.0:** s = 1.10.
    - M = −10 × 10⁶: undetermined, so R-PRES-COPY stays open (N2) ✓.
    - M = −5 × 10⁶: not flagged. But see C2.

## BLOCKING

### B1: the measured-ΔI floor lets a layout shortfall carried by instructions pass unpriced and unrecorded

**The design choice.** r3 computes g_f and g_c from the *measured* `dI` = inst(C) − inst(K) (`window_copy_r3.md:144`: "The P2 interval below is computed from the `dI` the sitting measures, not from 1.685 × 10⁹"). P1 accepts any `dI` from 1.0 to 2.4 × 10⁹, a band "asserted, not derived from a source". So `dI` carries everything that differs between C and K, not only the copy.

**Why that matters.** The document itself counts the LTO-regenerated handlers as the layout lottery: Context 4 says "Every change to the image re-rolls it", and 101 handlers differ between C and K. If K's regenerated handlers retire more instructions, `dI` falls and so does the floor, with no price and no record.

**My hypothetical.**
- K's handlers retire 0.6 × 10⁹ more instructions a window. That is 3 % of about 2 × 10¹⁰, and inside P1.
- So `dI` = 1.085 × 10⁹, which gives g_f = 2.82, g_c = 4.30 and band [2.31, 4.80].
- The sitting reads g = +2.5 with M = 0. That is **inside**: "the time is as predicted … the remedy works". R-LAYOUT-LOTTERY records nothing.
- Against the copy's own floor (static 1.685 × 10⁹, so 4.46), that is a 1.96-point shortfall. At 10 cycles that is about 26 × 10⁶ mispredicts' worth, more than R0460's whole flip scaled to a window (24 × 10⁶).
- At P1's edge (`dI` = 1.0 × 10⁹) the floor drops to 2.59: up to about 1.9 points, plus τ, absorbed.

**Why it matters.** This is the B1 class again: P2 absorbs a layout-state shortfall that never reaches P3. Two further points:
- The 1/3-cycle floor is least safe exactly for these interleaved handler instructions, whose cost can be below ΔI/3 through overlap.
- Nothing in the record bounds the size of this residual. Its only bound is P1's asserted band.

**Attempt 2 is partly at fault.** It called this option "better". I am correcting my predecessor here, as attempt 2 corrected attempt 1.

**Required:**
- Take the floor from the static copy count: `dI_s` = the tier check's per-line saving × lines in the window, deterministic, about 1.685 × 10⁹.
- Report the residual r = `dI` − `dI_s` in every window.
- Put r on P3's price list at 1/3 cycle per instruction, symmetrically:
  - r < 0 can explain a shortfall: attributed to layout and codegen, R-LAYOUT-LOTTERY recorded, R-PRES-COPY open.
  - r > 0 can explain a surplus: flagged.
- Alternatively, narrow P1 to a band derived from evidence and show the arithmetic that bounds the floor's movement within τ.
- Recompute the worked values and Q5.

### B2: the second closing clause of R-PRES-COPY rests on a false description of `logs/r0528_P1.log`, and the clause is undetermined (Manifest §6.4)

**What r3 says, in four places:** "That log is `r0530-bench` on `wbtest.adf`, another image and another disk … as rev 2 recorded it (`window_copy.md:245`, … `:246`)". The places are `window_copy_r3.md:188` and `adr_0072_a2.md:145` (Amends 3(c)), `:172` (Register) and `:192` (Q6).

**What the record says:**
- **The log holds three `t=` series.**
  - Two are `r0530-bench` on `wbtest.adf`: banners at `r0528_P1.log:28` and `:104`.
  - The third comes after "disk change requested: State of the Art" (`:167`) and the reset (`:180`). It is `r0530-bench` running ***State of the Art***.
- **R0528's own record names the third series as the control.** `releases/R0528_Presentation/docs/gate4_board_sitting.md:9`: "Swap to *State of the Art* … and Ctrl-Amiga-Amiga: the control run". `:16` says "approximate" refers to the warm reset, not to the disk. R0528's −2.2-point steady-state figure reproduces only against this series: mean 78.83 against 76.67 at t = 65–120 (my arithmetic). The `wbtest` series read 87–92.
- **Rev 2's own Part 5 was also on State of the Art.** `window_copy.md:243` defines it as `r0530-bench` on *State of the Art*, "recorded as **unlike**".
- So neither cited line carries "another disk", and the record contradicts it.

**Consequences:**
- The clause reads "the same `t=`" in a file where `t=` repeats three times, and r3's description points the reader at the wrong series.
- The outcome depends on which series is read. At K ≈ 82, the clause fails against the `wbtest` series (≈ 88–91) and passes against the right one (≈ 77–79).
- Q6 asks Francesco to keep or drop a ratified clause on a false premise.
- The error happens to fall on the conservative side (the row stays open). It is still an unsupported factual claim in a normative text, and the brief classes that as BLOCKING.
- Attempt 2 treated N1, the same class of error, as a condition. If Francesco prefers that precedent here, it is his call.

**Required.** In all four places:
- Name the series: `r0528_P1.log` from `:180` onward.
- Describe it truly: `r0530-bench` (unlike: A1.D4's `memcpy`, `window_copy.md:233`) on *State of the Art*, `t=` counted from a warm Ctrl-Amiga-Amiga reset, cited to R0528 `gate4_board_sitting.md:9, :16`.

## Conditions (to apply with the re-attempt)

- **C1: the floor's sentence is inverted and its assumption is unstated.**
  - `window_copy_r3.md:138` says "The **most** the removal can save is `dI` ÷ 3 cycles". It is the *least*; A2 Context 4 and Q5 say "at least".
  - Add the serial-phase assumption and why it errs safely for the copy (B1 handles the rest).
- **C2: "conservative on both sides" is false.** `window_copy_r3.md:141` prices the bill with u taken at the control.
  - **The surplus side.** In cycles, flagging needs 10|M| ≥ Z·Y_C²/((Y_C − S_c)·Y_K), where Z is the cycle surplus. That factor is about 1.21 at g = 8, so flags are about 21 % harder. Harder flags mean R-PRES-COPY closes more easily, which works against N2.
  - **Example (mine):** at g = 8, M = −6.5 × 10⁶:
    - the points rule gives b20 = 0.975 < 1.10, so the surplus is not flagged and the row may close;
    - exact cycles give 20|M| = 1.30 × 10⁸ ≥ Z = 1.215 × 10⁸, so it is undetermined and the row stays open.
  - **The shortfall side** stops being conservative below g ≈ −4.2.
  - **Fix:** state P3 in cycles and drop u.
    - X = Y_K − (Y_C − `dI_s`/3) and Z = (Y_C − `dI_s`/IPC_C) − Y_K;
    - compare them with 10|M| and 20|M|.
  - "0 to about 16 %" is about 10–17 % inside the band.
- **C3: the parts are too short for the rule.** Parts 1, 2 and 4 say "2 minutes".
  - The A1 run's own windows put t = 120 s at about 150 s of wall time, plus boot.
  - A capture stopped at 2 minutes ends near t ≈ 90, giving 6 steady-state windows, not the 12 that P2 and τ assume. (The 2026-10-08 captures reached t = 165, so in practice the parts ran longer than written.)
  - **Fix:** run each part until the status line shows t=125s, about 3 minutes.

## Minor notes

- **m1.** Add a `memaddr` case to `--selftest` (for example `'[x1], x2'`). Today the new raise is proven only by my probe.
- **m2.** `window_copy_r3.md:145`: of rev 2's band, 4.46–5.3 was reachable, not "only its top, 5.3".
- **m3.** τ: replace the "resolves 0.08" sentence with the mismatch-count argument above. It supports 0.5 better.
- **m4.** N3: `board_compare.sh:39-41` says DAMAGED also prints a verdict over 0..k−1 and exits 1 if that FAILs.
  - The run sheet should key on the verdict word or exit code, not on the word DAMAGED.
  - Voiding a DAMAGED run with PASS over k ≥ 3,000 is conservative and acceptable; say that it is deliberate.
- **m5.** Q5 says "derived from the control's repeat". The repeat is of `r0528-bench` without the instrument, so say that it is a proxy for C.
- **m6.** State in V or §6 that the governor never waits in the steady state (cumulative deficit, `main.c:1220-1228`). A wait would add spin instructions to `inst` and `cyc`.

## Status of attempt 2's items

| item | status |
|---|---|
| B1-r | attempt 2's hole closed; superseded by B1 above |
| N1 | R's description fixed ✓; clause kept verbatim ✓; but the new description is wrong (B2) |
| N2 | ✓ (C2 refines it) |
| N3 | ✓ |
| N4 | ✓, items (a)–(f) |
| N5 | ✓ |
| N6 | ✓ |
| minor notes | all applied: R19 (3) A1.D4, 1,005 [unverified], 4.7, live row, `a64.py` raise, P3 stricter, wall-time gap |

## Files

- **Reviewed:**
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_0072_a2.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy_r3.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/a2_prototypes/` (`iii.patch`, `ii16.patch`, `bench.patch`, `a64.py`)
- **Evidence:**
  - `/home/francesco/projects/Aminds/logs/r0528_P1.log`
  - `/home/francesco/projects/Aminds/logs/r0528_P2.log`
  - `/home/francesco/projects/Aminds/logs/r0532_A1.log`
  - `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate4_board_sitting.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy.md`
  - `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/docs/sources/a72_trm_r0p3_fetch_unit.txt`
  - `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/docs/gate4_sitting_result.md`
  - `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`
  - `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
  - `/home/francesco/projects/Aminds/tools/board_compare.sh`
- **Scratch (mine, kept):** `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/review_a2r3/` (`tree` = HEAD + `iii` + `ii16`, `tree2` = HEAD + `iii`, `run/probe_memaddr.py`)

Final approval of A2, and whether Gate 2 is re-attempted, rests with Francesco.
