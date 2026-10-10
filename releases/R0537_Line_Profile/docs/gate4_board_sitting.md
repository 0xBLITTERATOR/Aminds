# R0537 - Gate 4: the board sitting and its reading (sitting and reading 2026-10-10)

> **RULING, 2026-10-10 (Gate 5): Francesco ruled on L3 with the words "L3: a" - option (a) of §4.4.** L3 is evaluated over the four classes summed per window, tolerance 0.2 % kept; the per-class errors are recorded without a tolerance (ADR-0076 D9 annotation; `specs/line_profile.md` §6.5; `docs/adr_history.md`). **This is a rule change made after the data that fails the original form was seen.** Under the amended rule, re-run by `tests/host/lprof_sitting_rule.py` on the four unchanged captures (`logs/r0537_gate5_sitting_rule.log`), **L1-L7 hold in all four boots**: the worst summed closure error is 1.05e-4 (*State of the Art*, both boots), 9.3e-6 (*Capricorn One*), 8.2e-6 (*Workbench 1.3*) against 2.0e-3; the per-class errors (worst 2.53e-3 and 2.50e-3 in *State of the Art*, 4.83e-5, 2.45e-5) are recorded and not judged. **The release is FROZEN at Gate 5.** The text below is the Gate 4 reading as written on the day, with the L3 failure and its verdict **superseded by this ruling** wherever it appears (marked "[superseded]"); nothing else in it changed except §9's conditional label, §11 and §13.

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Francesco's Q2: Gates 1-5 of R0537 on Sonnet). No fallback was observed. Gate 4 is the board reading. Its authority is `specs/line_profile.md` revision 2: §3.1 (grammar), §4.1 (failure table), §6.4 (before anything is committed), §6.5 (pass rule L1-L7 and what is recorded), §6.6 (predictions Y1-Y3 and outcomes), §7.1-§7.2 (what R0538 takes and its formula). The sitting was Francesco's alone (`NEXT_BENCH_SITTING.md` §00000000000000). His report: *"Ok i log sono nella directory indicata"*. The session ran nothing on the board. Commits are local only: nothing pushed, nothing tagged.

**[Superseded by the ruling above: under the amended L3, L1-L7 hold in all four boots.] Verdict as written at Gate 4: L1, L2, L4, L5, L6 and L7 hold in all four boots. L3 FAILS as pre-declared, in both *State of the Art* boots, by a margin of 0.0025 against 0.0020, in two class-windows each (the same two in both boots).** The release is therefore **NOT FROZEN**. Nothing is wrong with the profile's bookkeeping that the data can show (lines are conserved exactly, time is conserved over the four classes to 1.05e-4, §4), but the rule is Francesco's (ADR-0076 D9, item (vi) of the six he ratified under Manifest §6.3) and a session does not amend a pre-declared rule after seeing the data it fails on. A **repeat of one boot would not help**: the two failing class-windows reappear to the digit in the second boot (§4). The decision is Francesco's; a recommendation is in §4.4. Everything below is recorded, and the R0538 preview of §9 was **conditional on that ruling** *[superseded: the ruling is (a), the preview is no longer conditional]* and is labelled "R0537's reading, not the decision".

## 1. The captures

| boot | image (`kernel8.img`, re-hashed at Gate 4, equal to Gate 3's and to the run sheet's) | original | committed copy |
|---|---|---|---|
| 1 | `r0537-k-lp-sota`, 949,724 B, `645c7fdda8c7b5c1000bb2f59e28c6213ecb4b519c0372ce74b091cf362292f8` | `logs/r0537_sota_1.log`, 369 lines, 248,139 B, sha256 `cc2656439fd2285f0f9dfa221fd2e8b65531b37a8bc3c3b14138498e35ec7a49`; 2 NULs, 344 CRs; **37 status lines, t = 5 ... 185 s** | `tests/target/01-k-lp-sota-1.log` |
| 2 | the same image, second cold start | `logs/r0537_sota_2.log`, 375 lines, 254,874 B, `58335ea8534014c3d0053bbe5b1f1de469173cb20a186e07c3fb577d9e0ae95a`; 1 NUL, 351 CRs; **38 status lines, t = 5 ... 190 s** | `tests/target/02-k-lp-sota-2.log` |
| 3 | `r0537-k-lp-capricorn`, 949,724 B, `3ec14d2d4b8f62afad09da969a1548369f3cb4bbdc964bb0474a289d6d296529` | `logs/r0537_capricorn_1.log`, 423 lines, 164,750 B, `cf3a6080e36b6ab7d4dae49c3896c09605c39b8d2a9dd66fe7a6c5581c8f8131`; 1 NUL, 399 CRs; **46 status lines, t = 5 ... 230 s** | `tests/target/03-k-lp-capricorn.log` |
| 4 | `r0537-k-lp-wb13`, 949,700 B, `1224a43e519d4ff21aee7797ac9620c3ac94a46492acb736cd89d1cddddd458e` | `logs/r0537_wb13_1.log`, 381 lines, 201,952 B, `9c032e5c21289e8f4f6229ef48b279e0eb272e04f23242e91b2e16b6a877be1d`; 2 NULs, 356 CRs; **40 status lines, t = 5 ... 200 s** | `tests/target/04-k-lp-wb13.log` |

- **Build provenance.** The three kernels were built from the clean commit `88848b33` (Gate 3 notes, "The three kernels"). `git diff --stat 88848b33 HEAD -- src include tools third_party CMakeLists.txt tests reference` is empty. The banners read `kickstart=yes music=on stages=off smp=on smp-bar=on line-profile=on` and the title's `disk=`. Every capture holds the three `[SMP] core n: arrived` lines (`arr_us` 5-6), 18 `[BAR] A` lines, `[BAR] B begin workers=0x7 ... cal=80`, one `[LP] cal` and one `[LP] begin`.
- **Card state, as reported.** Francesco reported nothing beyond "the logs are in the directory": no change to the card or the firmware, and no remark on the picture or the audio (the run sheet asked for one; the question is open). Each capture's storage lines list `/aminds/disks` as three entries (the ADF, its macOS `._` sidecar, the `parcheggio` folder), the arrangement of R0532's and R0536's sittings; the loaded disks' sha256 are `6eb968f6…` (State of the Art, the same as R0532's and R0536's), `47d891f1…` (Capricorn One) and `921ccb7e…` (Wb13_1).
- **Byte faults.** Every NUL sits on line 27 or 28, the line just before the banner. No NUL, no lost byte and no non-ASCII byte appears after the banner. `uart_rx_overruns=0` on every status line of every capture; `throttled=0x00000000` everywhere; no `WARNING` and no `FATAL` anywhere.
- **Length against the sheet.** The sheet said to stop at `t=180s` (boots 1, 2, 4) and `t=205s` (boot 3), "after the table, six more `[LP]` lines". Francesco stopped at t = 185, 190, 200 and 230 s. All four captures end after a complete window (§2); the extra windows are used. No finding.

## 2. The grammar check, and what it found (L7)

`bash tests/host/check_log_grammar.sh logs/r0537_<n>.log` on each original, **as Gate 3 wrote it, failed on all four at the same place**: `window of t=60s: 0 [LP] line(s) after the status line, want 6 (this line is '[R0454 KS] D8 [prime, run end]: path=dma dma_hold_episodes=…')` (lines 179, 178, 170, 170).

**This is not damage to the capture.** At the `t=60s` status line the guest's `on_status` callback prints the R0454 `D8 [prime, run end]` audio summary (`src/hal/rpi4/main.c:939`): a `D8` line, three indented continuation lines, an `audio delivery:` line and a blank line. In `guest.c` the callback runs at line 1249, the status line's newline follows, and `smp_lprof_after_status` is at line 1253, so the six `[LP]` lines come **after** the block. R0536's captures carry the same block after their `t=60s` line (`releases/R0536_Barrier_Instrument/tests/target/01-k-bar-b1.log:120`); R0536's checker did not mind, because it never required adjacency. Spec §3.1 says "after every status line, exactly six `[LP]` lines"; Gate 3's checker implemented that as "the next six lines" (`check_window`, `body[i + 1:i + 7]`), and LT9's goldens (built from the C's own output, which has no `D8` block) could not see it. **A defect of the Gate 3 checker, not of the specification and not of the capture.** Read literally, L7 would have dropped every window from `t=60s` on, left 6 counted windows against L5's 20, and tested the guest's audio summary, not the profile.

**The amendment** (`tests/host/check_log_grammar.sh`, `check_window`): directly after the status line, exactly the R0454 block shape (the `D8 [prime, run end]` line, 8-space continuation lines, the `audio delivery:` line, blank lines) is skipped, once; any other line there still leaves the window short. **Two LT9 cases were added** to `tests/host/run_unit_tests.sh`: the block between a status line and its `[LP]` lines passes; the block plus one foreign `[R0454 KS]` line fails. `run_unit_tests.sh`: **UNIT TESTS PASS** (LT1-LT11, with the two new LT9 cases; the 83 checks of `test_lprof.c`, LT11 live: ON equals OFF, `fold=a14edff66dd515c2`, the control `d5002fc09074f4fe`). `tests/check_line_profile.sh`: LP12 still passes. This is an edit of a Gate 3 test file at Gate 4, stated here and in the copies' headers; the Gate 3 notes record the file as Gate 3's.

**After the amendment all four originals pass**, and so do the four committed copies:

```
[PASS] grammar: r0537-k-lp-sota: K-LP, 3 [SMP] line(s) (G1,G1,G1), 20 [BAR] line(s), 224 [LP] line(s), 37 window(s), 37 status line(s), 0 latched W1
[PASS] grammar: r0537-k-lp-sota: K-LP, 3 [SMP] line(s) (G1,G1,G1), 20 [BAR] line(s), 230 [LP] line(s), 38 window(s), 38 status line(s), 0 latched W1
[PASS] grammar: r0537-k-lp-capricorn: K-LP, 3 [SMP] line(s) (G1,G1,G1), 20 [BAR] line(s), 278 [LP] line(s), 46 window(s), 46 status line(s), 0 latched W1
[PASS] grammar: r0537-k-lp-wb13: K-LP, 3 [SMP] line(s) (G1,G1,G1), 20 [BAR] line(s), 242 [LP] line(s), 40 window(s), 40 status line(s), 0 latched W1
```

The counts are exact: 2 + 6 × windows `[LP]` lines in every capture (224, 230, 278, 242). Each copy carries the provenance header of R0536's captures (image, size, sha256, source commit, date, card state as reported, the saved name, CRs and NULs removed, nothing else, no banner configuration) and says honestly that the original failed the unamended script. A `diff` of each copy's body against its original with CRs and NULs stripped is empty, and `lprof_sitting_rule.py` prints the same tables on the copies and on the originals (file names apart).

**Capricorn's tail after t = 205 s: undamaged.** The capture runs 5 windows past the sheet's stop (t = 210, 215, 220, 225, 230 s), through the whole onset band R-UART-RX-DAMAGE recorded (S3 after 215 s, S3b after 235 s). Every one of those windows has its status line and its six `[LP]` lines, in order, with the right `t=`; the arithmetic of §3.1 holds on all; the capture ends after the `t=230s` `md` line and a blank line, then picocom's own exit lines. No NUL, no lost byte, `uart_rx_overruns=0` on every line, `tx_stalls` rising only with the printing (5,358 at t = 200 s to 11,122 at t = 230 s). **No damage was seen anywhere**, in any boot. **R-UART-RX-DAMAGE is not reproduced and not refuted**: one adapter session on one day, with the onset band covered once.

**Wire volume (R-LPROF-PRINT).** The six `[LP]` lines of a window measured 5,145 B on average and 5,879 B at most in *State of the Art* (the spec expected 1-2 kB typical, 9.5 kB worst), 2,088 / 4,301 B in *Capricorn One* and 3,522 / 4,605 B in *Workbench 1.3*; the longest status line is 1,333 characters (spec: ≈ 1.3 kB). Within the budget of §3.3, and without damage.

## 3. Host checks re-run at Gate 4

| check | result | log (git-ignored) |
|---|---|---|
| `tests/host/run_unit_tests.sh` (LT1-LT11, LT11 live with the ROM, no SKIP; with the two new LT9 cases) | **UNIT TESTS PASS** | `logs/r0537_gate4_unit.log` |
| `LP_BUILD_DIR=build-r0537-k-lp-sota-rpi4 tests/check_line_profile.sh` | **13 rules, 0 failed, no SKIP** (LP13 on the real K-LP ELF) | `logs/r0537_gate4_structural.log` |
| `tests/host/mutate_lprof.sh` (re-run after the checker amendment) | **61 of 61 killed**, unmutated copy passes on a real K-LP build and with the live test | `logs/r0537_gate4_mutants.log` |
| `tests/check_reference_frozen.sh` | `reference/` = `8aa205e5` + R0530, R0531 | - |
| `tests/host/untouched_set.sh` | empty intersection beyond the five declared files | - |

Host `verify` was not re-run: no file it compiles changed since `88848b33` (Gate 3: rc 0, 31,336 PASS / 0 FAIL, `logs/r0537_verify.log`).

## 4. The reading, rule by rule (§6.5)

`python3 -I -B tests/host/lprof_sitting_rule.py --preview logs/r0537_sota_1.log logs/r0537_sota_2.log logs/r0537_capricorn_1.log logs/r0537_wb13_1.log` (output kept in `logs/r0537_gate4_sitting_rule.log`). **`lprof_sitting_rule.py` was tested before the real captures** on a boot assembled from the code's own output (LT9's `lp.log`: three identical synthetic windows). There it correctly reported L3, L4, L5 and L6 as failing (the fixture's `bar:` field and `lp:` field are not about the same lines, its calibration has `merge=0`, it has 3 windows), L1, L2, L7 as holding, and printed the tables and the preview mechanics; so the rules can fail. On the real captures:

| rule | sota 1 | sota 2 | capricorn | wb13 |
|---|---|---|---|---|
| L1 release | holds | holds | holds | holds |
| L2 instrument sound | holds | holds | holds | holds |
| **L3 closure** (per class, as pre-declared) *[superseded]* | **FAILS** (2 class-windows) | **FAILS** (the same 2) | holds | holds |
| **L3 closure, amended: four classes summed (Francesco, "L3: a")** | **holds**, worst 1.05e-4, 32 windows | **holds**, worst 1.05e-4, 33 windows | **holds**, worst 9.3e-6 | **holds**, worst 8.2e-6 |
| L4 coverage, bookkeeping | holds | holds | holds | holds |
| L5 windows (≥ 20 valid, t ≥ 30) | holds, 32 of 32 | holds, 33 of 33 | holds, 22 of 41 | holds, 35 of 35 |
| L6 calibration | holds | holds | holds | holds |
| L7 grammar | holds (amended script, §2) | holds | holds | holds |

### 4.1 L1 and L2 - hold
Every status line of every boot reads `smp=3/3` (37 + 38 + 46 + 40); no `WARNING smp:`, no `[SMP] FATAL`, no `no arrival`; the three core lines `arrived`. In every boot: one `B1`, the **eighteen** `B2` lines in order (`n=65536`, `to=0`), `chk=0` on all sixteen that carry a number, `B5` with `workers=0x7`. In every valid window `to=0`, `dead=0x0`, `ms=0` against `rd` of 1.59 M (sota 1), 1.63 M, 1.50 M and 2.39 M, `nf` ≥ 40 for each class, `rl` rounds > 0.

### 4.2 L4, L5, L6 - hold
**L4**: in every valid window `n_A + n_B + n_1 + n_3 + ro` equals the sum of the four `bar:` `lines` **exactly**; `ro` = 0 in all windows of all boots, `pr` = Σn (so `u` = 0 = `ro`), `neg` = 0, `bad` = 0 on all 161 status lines. **L5**: the windows with `t ≥ 30 s` are valid when `late == fields`; *Capricorn One* has 22 of 41, because in 19 windows (t = 60-105 s, 140-180 s) the governor waited (`ratio` 100): the machine was faster than real time there, and the wait is inside the interval. Those are the light phases; the windows where the machine cannot keep up (`ratio` 75-77, t = 185-200 s, the `$2000` phase) are all valid, and so are the five windows after the sheet's stop. **L6**: `d_in` 76/76/76 (wb13: 76/76/152, `max ≤ 2 × min` exactly), `d_tot` 242, `s_in` 76/84/85, `s_tot` 189, `merge` 2,758 / 2,762 / 2,766 / 2,765, the `begin` line equal to the specification's. The calibration is the same to the cycle in the four boots, so `d_out` = 166 and `s_out` = 105.

### 4.3 L3 - FAILED as pre-declared *[superseded by the ruling: see §4.5]*; what the data shows
L3 is `|ΣI_c + ΣD'_c − cpl_c × lines_c| ≤ 0.002 × cpl_c × lines_c` per class, per valid window. Over the 128 class-windows of *State of the Art* boot 1 (132 in boot 2) **two exceed it**, in both boots the same two: **t = 135 s, class 3: −0.00253 (−5.47 M cycles = −45.7 lines' worth) and t = 160 s, class A: −0.00250**; (boot 2: −0.0025 and −0.0025). *Capricorn One* (88 class-windows) and *Workbench 1.3* (140) pass with a worst error of **4.83e-5** and **2.45e-5**, a factor 40-80 inside the tolerance.

| | window-by-window relative error of ΣI + ΣD' against cpl × lines |
|---|---|
| sota 1, per class | sd 8.6e-4, mean ≈ 0 (A -2.1e-5, B +5.0e-5, 1 +1.6e-4, 3 -1.8e-4), max 2.53e-3; 2 of 128 above 2e-3 |
| sota 2, per class | sd 8.5e-4, max 2.50e-3; 2 of 132 above 2e-3 |
| **sota, the four classes summed per window** | **max 1.05e-4** (both boots), mean -1.5e-6 / -1.0e-6, sd 4.4e-5 |
| capricorn: per class / summed | max 4.83e-5 / 9.3e-6 |
| wb13: per class / summed | max 2.45e-5 / 8.2e-6 |
| sota, correlation boot 1 against boot 2 of the 128 common class-window errors | **1.000**, mean absolute difference 1.35e-5 |

**Reading** [inferred where marked]:
1. **Lines are conserved exactly** (L4), and **time is conserved over the four classes** to 1.05e-4 (a tenth of the tolerance, the same order as the spec's own derivation, 1e-5, which the other two titles meet: 9e-6 and 8e-6). Per class the error has a zero mean and a sd of 8.6e-4: time moves from one class to another, it is not lost or counted twice.
2. **It is deterministic.** The error of each class-window repeats to a mean of 1.35e-5 between the two boots (correlation 1.000). A repeat of one boot would give the same two failures; it would not suffice, and nothing that depends on the receive path, the temperature or the card is involved.
3. **Likely cause** [inferred, not shown]: the profile cuts a field at the end of its last replay, R0536 at the boundary read; the two cut points differ by a lag that is the same for the lines of the field but not from field to field. A class's sum then picks up `λ_f − λ_{f−1}` for each of its fields, where the previous field belongs to another class; the sum over the four classes telescopes, a class alone does not. The spec's derivation (§6.5, L3) assumed that lag is "a few hundred cycles"; in *State of the Art* it varies by up to hundreds of thousands (a field's last line can be a heavy one). *Capricorn One* and *Workbench 1.3* have much flatter line costs and the derivation holds there. The data in the captures cannot prove this: per-field values are not printed.
4. **Effect on the numbers R0538 takes.** R0538 reads the OFF classes (A and B). Their pooled closure error is at worst −134 cycles a line in *State of the Art* (0.1 % of the line, 0.2 % of `B̄`; t = 180 s, both boots) and +2 in the other two titles. Against margins of 20,000+ cycles to the bar (§9) it changes no conclusion; it matters for a decision within `δ` of the bar, which none of the four titles is.

### 4.4 What Francesco decides about L3 (a recommendation, not an amendment) *[decided: (a), §4.5]*
The pre-declared rule is ADR-0076 D9 / spec §6.5, ratified with the six items of Manifest §6.3. The session does not change it. Options, with the recommendation first:
- **(a) Amend L3 to be evaluated over the four classes summed per window** (tolerance 0.2 % kept; measured worst 1.05e-4 and 9e-6, margins 19× and 200×), and record the per-class errors without a tolerance (their sd is in the table above). The property L3 exists to test (§4.1: "the profile loses or double-counts time or lines") is the sum's; the class split of a field is R0536's instrument's business. This is the telescoping argument above, [inferred], and it changes a rule after the data that fails it was seen: the record says so.
- **(b) Widen the per-class tolerance** (e.g. to 0.5 %). Fits the failing windows, tests less; not recommended.
- **(c) Keep L3 as written**: the release stays not frozen; the histograms are "not used" (spec §6.6, L3 row); the profile would need a Gate 3 revision that no data here motivates. Not recommended.
- **A repeat sitting** is not asked for under any option.

### 4.5 The ruling and L3 under the amended rule (Gate 5, 2026-10-10)
Francesco ruled on 2026-10-10: **"L3: a"**. L3 is now: in every valid window, `|Σ_c(ΣI_c + ΣD'_c) − Σ_c cpl_c × lines_c| ≤ 0.002 × Σ_c cpl_c × lines_c`, the sum over the classes with `nf` > 0; the per-class errors are printed with no tolerance. **The rule was changed after the data that fails the original form was seen**; the numbers in §4.3 are the ones he saw, and the argument for (a) is §4.3's item 3, which is [inferred] and not proved by the captures. `lprof_sitting_rule.py` was amended (`l3_window`, `--selftest`: seven cases, among them per-class deviations of 0.25 % that cancel in the sum pass, and a summed shortfall of 0.5 % fails) and re-run, unchanged captures, `logs/r0537_gate5_sitting_rule.log`:

| | sota 1 | sota 2 | capricorn | wb13 |
|---|---|---|---|---|
| L3 amended: worst summed error (tolerance 2.0e-3) | 1.05e-4 (t=75 s), 32 windows | 1.05e-4 (t=175 s), 33 windows | 9.31e-6 (t=50 s), 22 windows | 8.15e-6 (t=145 s), 35 windows |
| recorded, no tolerance: worst per-class error | 2.53e-3 (t=135 s, class 3), 128 class-windows | 2.50e-3 (t=135 s, class 3), 132 | 4.83e-5 (t=125 s, class B), 88 | 2.45e-5 (t=45 s, class B), 140 |
| L1 L2 L4 L5 L6 L7 | hold | hold | hold | hold |

**OVERALL: L1-L7 hold in every boot** (exit 0). Everything else in the script's output (recorded tables, predictions, preview) is byte-identical to the Gate 4 run (`logs/r0537_gate4_sitting_rule.log`): only the L3 lines and the OVERALL line differ. The margin of the summed error to the tolerance is 19x (*State of the Art*), 200x and 240x. A reader should not take the amended L3 as a rule that was met in advance: it was chosen with the failing numbers in view.

## 5. Recorded tables (§6.5 "Recorded, not judged")

`lprof_sitting_rule.py` prints, per boot and per window: the four classes' lines and `cpl`; for the OFF classes pooled `D̄`, `Ī`, `P̄`, `R̄`, `H̄` (in-bracket costs removed for `P̄ R̄ H̄`), `np/n`, `nr/n`, `nh/n`, `B̄` uncorrected and corrected, the share `ΣD'/(ΣI + ΣD')`; the share and corrected `B̄` per class; per boot the pooled values, the `e` histograms' pooled counts and quantiles, the marginals, the used record sizes, `ro` `pr` `neg` `bad`. **All of it is in `logs/r0537_gate4_sitting_rule.log`; the pooled values (valid windows with `t ≥ 30 s`, OFF classes A + B, cycles per line) are:**

| | sota 1 | sota 2 | capricorn | wb13 |
|---|---|---|---|---|
| valid windows (t ≥ 30) / counted OFF lines | 32 / 1,089,652 | 33 / 1,123,858 | 22 / 748,626 | 35 / 1,191,840 |
| `cpl` A / B / 1 / 3 (lines-weighted) | 115,522.5 / 115,627.1 / 116,127.2 / 116,259.5 | 115,653.8 / 115,668.8 / 116,205.5 / 116,447.7 | 104,551.0 / 104,482.5 / 105,054.7 / 105,395.2 | 107,503.3 / 107,509.6 / 108,081.7 / 108,466.6 |
| `D̄` (`ΣD'/n − d_in`) | 50,349 | 50,470 | 37,192 | 43,333 |
| `Ī` | 65,151 | 65,117 | 67,250 | 64,099 |
| `P̄` / `R̄` / `H̄` | 423.4 / 4,125.8 / 494.9 | 425.2 / 4,126.8 / 487.7 | 478.9 / 3,943.2 / 649.9 | 478.8 / 4,347.7 / 4,449.2 |
| `np/n` / `nr/n` / `nh/n` (spans a line) | 3.302 / 1.003 / 0.556 | 3.295 / 1.004 / 0.552 | 4.363 / 1.003 / 0.778 | 4.539 / 1.003 / 6.472 |
| `B̄` uncorrected / corrected | 59,699 / 59,022 | 59,669 / 58,994 | 61,661 / 60,850 | 53,814 / 52,387 |
| **share `ΣD'/(ΣI + ΣD')`, OFF pooled** | **43.63 %** | **43.70 %** | **35.66 %** | **40.38 %** |
| the same, per window: min / max | 32.10 % / 47.37 % | 32.09 % / 47.42 % | 19.40 % / 41.95 % | 39.59 % / 40.63 % |
| the same, per class pooled A / B / 1 / 3 | 43.64 / 43.62 / 43.42 / 43.29 % | 43.70 / 43.71 / 43.49 / 43.32 % | 35.63 / 35.68 / 35.51 / 35.29 % | 40.38 / 40.38 / 40.16 / 40.03 % |
| `B̄` corrected per class A / B / 1 / 3 | 58,984 / 59,060 / 59,535 / 59,773 | 58,999 / 58,989 / 59,507 / 59,844 | 60,899 / 60,801 / 61,341 / 61,781 | 52,388 / 52,386 / 52,933 / 53,309 |
| used record `rec`: mean entries / words a line; max entries / max words | 23.9 / 20.8; 82 / 40 | 23.8 / 20.8; 82 / 40 | 15.4 / 15.3; 40 / 40 | 33.2 / 32.8; 54 / 40 |
| `ro` / `pr` / `neg` / `bad` | 0 / 2,180,213 / 0 / 0 | 0 / 2,248,541 / 0 / 0 | 0 / 1,498,814 / 0 / 0 | 0 / 2,384,928 / 0 / 0 |
| `mb` (bus line) p50 / p99, 2,048-cycle bins | 56,320 / 70,656 | 56,320 / 70,656 | 56,320 / 76,800 | 50,176 / 68,608 |
| `md` (Denise) p50 / p99 | 56,320 / 64,512 | 56,320 / 64,512 | 48,128 / 56,320 | 48,128 / 101,376 |

The `e` histograms (OFF classes pooled; bins of 128 cycles over [−8,192, +16,384), an underflow and an overflow bin) are summarised by the fraction of lines with `e ≥ 0` (the Denise unit would be the critical one) and with `e ≥ −384` (Y2's `e¹ + 400 > 0` proxy), and by bin-midpoint quantiles:

| grouping | sota 1: `e ≥ 0` / `≥ −384` / underflow | sota 2 | capricorn | wb13 |
|---|---|---|---|---|
| `e¹` (D alone) | **44.39 % / 45.67 % / 28.1 %** | 45.15 % / 46.49 % / 27.5 % | 4.17 % / 4.59 % / 64.1 % | 6.72 % / 6.73 % / 21.8 % |
| `e²` (D + P) | 45.87 / 47.20 / 27.1 % | 46.69 / 48.05 / 26.5 % | 4.62 / 4.97 / 61.6 % | 6.74 / 6.78 / 21.8 % |
| `e³` (+ R) | 60.91 / 62.07 / 21.7 % | 61.66 / 62.82 / 21.2 % | 22.70 / 24.74 / 49.1 % | 75.82 / 77.37 / 20.6 % |
| `e⁴` (+ H) | 62.54 / 63.63 / 21.2 % | 63.26 / 64.35 / 20.8 % | 25.91 / 27.70 / 48.6 % | 78.20 / 78.20 / 20.2 % |
| `e¹` quantiles p50 / p90 / p99 | −1,472 / 6,592 / 11,456 | −1,216 / 6,592 / 11,456 | below −8,192 / −3,008 / 1,728 | −3,776 / −1,856 / above range |

(*Workbench 1.3*'s `H̄` of 4,449 and 6.47 drain spans a line, against 0.55-0.78 elsewhere, is a finding about that title's drain cadence, not an error: the drain runs every 32 machine steps (spec §0.15) and the idle Workbench machine takes many more steps a line. It is why *Workbench 1.3*'s `e⁴` is so different from its `e¹`.)

**The two *State of the Art* boots, side by side** (pooled valid windows): `cpl` 115,576.0 / 115,662.1 (0.07 %), `D̄` 50,349 / 50,470 (0.24 %), corrected `B̄` 59,022 / 58,994 (0.05 %), share 43.63 / 43.70 %. Window by window, `D̄` agrees to a mean absolute difference of 5 cycles (correlation 1.0000), corrected `B̄` to 154 (0.9989), `cpl_A` to 146 (0.9996): the machine is deterministic and the windows repeat; **a second boot does not average the per-window spread down** (R-LPROF-POOL, as at R0536).

**R0536's quantities in this image** (`bar:` fields of the valid windows, t ≥ 30 s; K-LP's own, nothing is compared across images, the window sets differ from R0536's t = 65-120 s):

| | sota 1 | sota 2 | capricorn | wb13 |
|---|---|---|---|---|
| `X` per line (`xsv/lines`) / per boundary, class 1 | 222.1 / 303.4 | 222.0 / 304.4 | 303.8 / 303.8 | 342.8 / 342.8 |
| `X` per line, class 3 | 388.8 | 387.5 | 535.7 | 567.2 |
| `C_1` pooled; per-window mean ± standard error | **330.3**; 314.0 ± 105.7 | **322.3**; 310.3 ± 102.6 | **234.1**; 223.6 ± 99.4 | **232.5**; 229.4 ± 30.1 |
| `C_3` pooled | 296.0 | 398.9 | 342.7 | 392.9 |
| `cpl_1 − cpl_OFF` (= `X/line + C_1`), `cpl_3 − cpl_OFF` | 552.4, 684.7 | 544.3, 786.4 | 537.9, 878.4 | 575.3, 960.2 |
| `δ_C = cpl_A − cpl_B` pooled; per-window sd | −104.6; 1,176 | −15.0; 1,111 | +68.5; 252 | −6.4; 261 |
| `x_d` p50 / p99 / max per window, ticks (54 MHz) | 12-13 / 42-56 / 87-118 | 12-14 / 42-55 / 89-130 | 12-14 / 31-54 / 65-145 | 13-14 / 51-54 / 100-138 |
| `lag` (max, classes 1 and 3) | 0 | 0 | 0 | 0 |
| `rl / rounds` | 10.4-18.4 | 10.4-18.4 | 8.3-12.9 | 17.3 |

`C_1` is about 230-330 here against R0536's ≈ 497 (its t = 65-120 s windows, a different window set); with a per-window standard error of 100 (30 for *Workbench 1.3*, whose per-window spread is small), the noise-floor reading of R0536 (§5.3) stands: a single title's `C` is known to ± 200 at two standard errors.

## 6. Denise's share of the line on the board (the number the milestone was waiting for)

**R0533 assumed the host's 26-33 %. On the board `ΣD'/(ΣI + ΣD')` over the OFF classes is 43.6-43.7 % in *State of the Art* (per window 32-47 %), 35.7 % in *Capricorn One* (per window 19-42 %), and 40.4 % in *Workbench 1.3* (per window 39.6-40.6 %).** In cycles: `D̄` ≈ 50,400, 37,200 and 43,300 of a line of ≈ 115,600, 104,500 and 107,500. The profile's `D` is the replay of the closed record on core 0 (the `Draw` of the `lp:` field less `d_in`); `Ī` ≈ 64,000-67,000 is the rest of the line. [The host figures were gprof shares of the Reference's whole run, a different measure; the board figure is the time inside the bracket.]

**The fraction of lines where Denise would be the critical unit** (`e¹ ≥ 0`: Denise alone, beside the bus, takes longer than the bus's own line; the `e¹ ≥ −384` figure is Y2's): ***State of the Art* 44.4 % / 45.1 %** (boots 1/2; 45.7 % / 46.5 % at −384), ***Capricorn One* 4.2 %** (4.6 %), ***Workbench 1.3* 6.7 %** (6.7 %). With the host-facing spans added (`e⁴`): 62.5 / 63.3 %, 25.9 %, 78.2 %. A line in which Denise is critical is a line the beside core's work, not the bus core's, sets; how much it costs is the stall of §9 (a few percent of the line in *State of the Art*).

## 7. Predictions (§6.6), recorded, not judged

| # | prediction | reading | outcome |
|---|---|---|---|
| Y1 | `ΣD'/(ΣI + ΣD')` over the OFF classes, pooled over *State of the Art*, 20-40 % | **43.63 %, 43.70 %** (boots 1, 2), pooled 43.67 % | **falsified**, above the range by 3.6-3.7 points. (Recorded for comparison: *Capricorn One* 35.66 % inside; *Workbench 1.3* 40.38 % just above.) |
| Y2 | fewer than 5 % of the OFF lines with `e¹ + 400 > 0` (bins ≥ 61 plus overflow) | ***State of the Art* 45.67 %, 46.49 %** (pooled 46.08 %) | **falsified**, by a factor of 9. **This is the one R0538 most needed** (spec §6.6): a large fraction of lines in which Denise would be critical. (Comparison: *Capricorn One* 4.59 % - inside; *Workbench 1.3* 6.73 % - outside.) |
| Y3 | corrected `B̄` of class 1 minus the OFF classes within ±300 of `cpl_1 − cpl_OFF` of the same boot (= `X/line + C_1`), and `D̄` within ±150 | sota 1: `B̄` +512.9 against `cpl` +552.4 (difference 39.5), `D̄` +2.6; sota 2: +513.3 against +544.3 (31.0), `D̄` −5.4. (Comparison: capricorn 47.5 and +33.5; wb13 29.0 and +2.2) | **confirmed**: the shadow's cost lands in the bus line (`B̄`), not in Denise's replay (`D̄`), as R0536 measured |

Y1 and Y2 are findings for Francesco, not failures. They do not touch an L-rule. Y2 is the reason the preview below has a real stall term in *State of the Art*.

## 8. R0538's inputs recorded (spec §7.1)

Every item of §7.1 is in the captures and in the log of the rule script: `cal` (80), the `rt-*`/`ping-*`/`star-*` and `xd50/xd99/xdmax` of the 18 `B2` lines; per class `nf/cpl/lines`, `nbv/xsv/x50/x99/xmax`, `xd=`, `wt=`, `rl=`; `[LP] cal`; the `lp:` fields with `rec`, `ro`, `pr`, `neg`, `bad`; and the six `[LP]` lines per window. The windows with `t ≥ 30 s` and `late == fields` are 32, 33, 22 and 35. `κ` per window is computed in the preview from each window's own `np`, `nr`, `nh`, `n` and R0536's `lines/nf`: **1,169 cycles** (1.0 % of the line) in *State of the Art*, **1,412** (1.4 %) in *Capricorn One*, **2,521** (2.3 %) in *Workbench 1.3*. [The Gate 1 estimate was 0.85-1.0 %; the sitting's counts replace it. *Workbench 1.3* is higher because of its 6.5 drain spans a line. κ is the warm-loop cost, a lower bound (R-LPROF-WARM).]

## 9. R0537's reading of R0538's formula - NOT THE DECISION (no longer conditional: L3 was ruled (a), §4.5)

R0538 decides, with `δ` and `r` re-read. This is arithmetic on the printed data under spec §7.2, produced by `lprof_sitting_rule.py --preview`; it is here so that Francesco can see what the number he is deciding the rule for looks like. *[Gate 4 text, superseded: "Per the spec's outcome table, with L3 failing the histograms are not used; they are shown for that ruling." L3 holds under the ruling, so the histograms are used; this is the preview R0538 takes as its input, still not a go/no-go.]*

**How it is computed.** Per valid window (t ≥ 30 s): `B̄` = the OFF classes' corrected value; `X̄` = `xsv_1 / lines_1` and `C` = `cpl_1 − cpl_OFF − X̄`, class 1 (k = 1, one beside core), `C` pooled over the title's valid windows (a window's own `C` is too noisy: per-window sd ≈ 600 in *State of the Art*, 470 in *Capricorn One*, 180 in *Workbench 1.3*); `x` = the window's own `x_d` p50 / p99 / max (`bar:`'s `xd=` in 54 MHz ticks × 27.91 cycles); `Stall^g(x)` = `(1/n_e) Σ count_b · max(0, e_b + x − C)` from that window's own `e^g` histogram, the overflow through its sum, the underflow 0 (exact for `x ≤ 8,192`; the largest `x` is 4,047); `T̄^g(x) = B̄ + X̄ + C + Stall^g(x)`; `S` = `cpl_OFF − κ`; `G^g = S / T̄^g`; the bar `T̄ ≤ 96,450` (the real-time line, G0 §2.4), equivalently `G ≥ 100/r` = `S / 96,450`. The tables pool the windows by their OFF line counts.

**Per title and grouping** (*State of the Art*: both boots pooled, 65 windows, `S` = 114,450, `100/r` = **1.187**, `B̄` 59,008, `X̄` 222, `C` 326; boot 1 and boot 2 separately differ by under 0.5 % in every `T`). `T̄` in cycles / `G` at `x` = p50, p99, max; `ρ` is the beside core's mean load `mean(Y^g)/T̄^g(p99)`:

| title (S, 100/r) | g | `ρ` | x = p50 | x = p99 | x = max | clears 96,450? |
|---|---|---|---|---|---|---|
| ***State of the Art*** (114,450; 1.187) | 1 (D) | 0.811 | 61,698 / 1.855 | 62,172 / 1.841 | 62,978 / 1.817 | yes |
| | 2 (+P) | 0.815 | 61,886 / 1.849 | 62,376 / 1.835 | 63,216 / 1.810 | yes |
| | 3 (+R) | 0.842 | 64,572 / 1.772 | 65,209 / 1.755 | 66,240 / 1.728 | yes |
| | 4 (+H) | 0.845 | 64,894 / 1.764 | 65,546 / 1.746 | 66,596 / 1.719 | yes |
| ***Capricorn One*** (103,105; 1.069) | 1 | 0.607 | 61,447 / 1.678 | 61,475 / 1.677 | 61,576 / 1.674 | yes |
| | 2 | 0.615 | 61,465 / 1.677 | 61,496 / 1.677 | 61,618 / 1.673 | yes |
| | 3 | 0.671 | 61,936 / 1.665 | 62,167 / 1.658 | 62,681 / 1.645 | yes |
| | 4 | 0.679 | 62,106 / 1.660 | 62,365 / 1.653 | 62,923 / 1.639 | yes |
| ***Workbench 1.3*** (104,985; 1.088) | 1 | 0.776 | 55,783 / 1.882 | 55,856 / 1.880 | 56,103 / 1.871 | yes |
| | 2 | 0.784 | 55,815 / 1.881 | 55,893 / 1.878 | 56,252 / 1.866 | yes |
| | 3 | 0.821 | 57,887 / 1.814 | 58,717 / 1.788 | 60,091 / 1.747 | yes |
| | 4 | 0.842 | 61,656 / 1.703 | 62,491 / 1.680 | 63,866 / 1.644 | yes |

(Pooled over the title's valid windows; `S` and `100/r` are the title's means. *Capricorn One*'s pooled windows are the heavy ones - the light ones were governor-waited and are not valid - but its `S` of 103,105 is a mean over t = 30-230 s, not its peak.)

**The heaviest phase, per title** (the window of largest `S`; and for g4 also the window of largest `T̄^4`; 5-second windows):

| title | heaviest window by `S` | `S` / `100/r` | g1: `T̄` / `G` (p99) | g4: `T̄` / `G` at p50, p99, max | `ρ⁴` |
|---|---|---|---|---|---|
| *State of the Art* | t = 90 s (both boots) | 121,102 / 1.256 | 65,915 / 1.837 | 69,494 / 1.743; 70,423 / 1.720; 71,858 / 1.685 | 0.877 |
| *Capricorn One* | **t = 195 s** (the `$2000` phase, `ratio` 75) | **125,938 / 1.306** | 76,059 / 1.656 | **76,261 / 1.651; 76,325 / 1.650; 76,432 / 1.648** | 0.661 |
| *Workbench 1.3* | t = 50 s (g4's largest `T̄` is t = 30 s: 64,436 / 65,085 / 66,147) | 109,233 / 1.133 | 60,185 / 1.815 | 64,148 / 1.703; 64,727 / 1.688; 65,918 / 1.657 | 0.806 |

The five heaviest windows of each title pooled (a 25 s phase) give the same picture: *State of the Art* g4 68,482 / 1.765 at p99 (`S` 120,840); *Capricorn One* 73,159 / 1.683 (`S` 123,092); *Workbench 1.3* 64,678 / 1.680 (`S` 108,690).

**What the preview says plainly** (R0537's reading, not the decision):
- **Every title's heaviest phase clears the bar in this arithmetic**, at every grouping and every `x` up to the largest measured. The largest `T̄` of any window of any title and any `g`, `x` is **76,432** (*Capricorn One*, t = 195 s, g4, `x` = max) against 96,450: a margin of 20,000 cycles (21 %). No window of any title exceeds the bar: 0 of 65, 0 of 22, 0 of 35, for g1 and g4 at p50, p99 and max. `G` is 1.64-1.88 where `100/r` is at most 1.306.
- **The heaviest phase of the acceptance set is *Capricorn One*'s `$2000` phase (t ≈ 185-200 s)** both by the unprofiled line (`S` ≈ 126,000, 1.306 on the bar) and by `T̄` (76,000); *State of the Art*'s heaviest is 121,100 / 70,400. R0533's choice of *State of the Art* as the heaviest (R-BAR-HEAVIEST) is not what the board shows by either measure, though the margin between the two is small by `S`.
- **`T̄` is the bus core's line**, `B̄` + `X̄` + `C` ≈ 59,600 (*State of the Art*): the stall adds 2,100-3,400 cycles (about 3.5-5.5 % of the line) at g1 and 5,300-7,000 at g4 (*State of the Art*, `x` = p50 ... max). The uncertain term is not the stall but the beside core: `ρ⁴` is **0.845** pooled in *State of the Art* (up to 0.887 in a window), 0.842 in *Workbench 1.3* (up to 0.852), 0.679 in *Capricorn One* (up to 0.854); no window of any title reaches 1. A beside core running Denise (and Paula, presentation and the drain) at 85-89 % load in the worst windows, with cold caches (R-LPROF-COLD) and no queue model, is where a decision would be weak - not at the bar.
- **The caveat the spec does not carry.** `B̄` excludes `P`, `R`, `H` for every grouping (spec §7.2, ADR-0076 D4). For g1-g3 the spans that stay on core 0 should be added to the line and subtracted from the slack. The script prints it as `uT` (g1 at p99, *State of the Art*: 65,295 instead of 62,172; Capricorn 66,463; Workbench 1.3 64,513; g4 is unchanged by definition). Even so the largest is 81,308 (*Capricorn One*, t = 195 s, g1), 15,000 under the bar. [R0538 should decide which reading the formula means; the spec text is what is printed.]
- **What this is not**: a go/no-go (R0538's, with `δ` and `r`), a model of queueing (a late Denise delays later lines; the mean stall is a lower bound), a measurement of the write side (R-BAR-WRITESIDE, Francesco's Q4 "no"), or the cost of the profile on its own scale (`κ`, a lower bound).

## 10. Tree state

Changed by this Gate 4 (all under `releases/R0537_Line_Profile/` except the state file and `NEXT_BENCH_SITTING.md`): `tests/host/check_log_grammar.sh` (the `D8` block, §2), `tests/host/run_unit_tests.sh` (two LT9 cases), `tests/host/lprof_sitting_rule.py` (new), `tests/target/01..04-k-lp-*.log` (new), this file, the Release Document's Gates table, `SMP_SUBSTRATE_MILESTONE_STATE.md` and `NEXT_BENCH_SITTING.md`. Nothing under `src/`, `include/`, `tools/`, `third_party/`, `reference/`, the CMake files or `tests/` (the repository-level checks) was edited at Gate 4.

## 11. Register consequences (as written at Gate 4; the states marked CLOSED / KEPT / passes are those of the Gate 5 freeze, applied in `SMP_SUBSTRATE_MILESTONE_STATE.md`)

| row | state after this Gate 4 |
|---|---|
| **R-BAR-JOINT** | **CLOSED at the Gate 5 freeze (ruling "L3: a")**; Gate 4 text: data in hand, closure waits on the L3 ruling: the `e` histograms exist for four groupings, three titles, L4 holds exactly; L3 failed on two *State of the Art* class-windows (§4). It closes at the freeze if Francesco rules (a): he did. |
| **R-BAR-RECSIZE** | **data in hand** (Denise's exact used sizes, §5): mean 15-33 entries and 15-33 words a line, **max 82 entries and 40 words** over all four captures (record capacities 320 and 320); Paula's list stays read at capacity (A-Q2 (a)). **CLOSED at the Gate 5 freeze.** |
| **R-BAR-HEAVIEST** | **updated**: by the board, the heaviest phase is *Capricorn One*'s `$2000` phase at t ≈ 185-200 s (`S` ≈ 126,000, `100/r` 1.306), not *State of the Art* (121,100; 1.256). R0538 re-reads `r` per title from the OFF classes: *State of the Art* `S` 114,450 (pooled), 1.187; Capricorn 103,105, 1.069; Workbench 1.3 104,985, 1.088 (window means; the peaks above). |
| **R-DN6** (attribution) | **gains its first board attribution**: Denise's replay is **43.6 %** of *State of the Art*'s line (per window 32-47 %), 35.7 % of *Capricorn One*'s (19-42 %), 40.4 % of *Workbench 1.3*'s; `D̄` ≈ 50,400 / 37,200 / 43,300 cycles a line. The row's text and owner stand (Components on Cores). |
| **R-UART-RX-DAMAGE** | **not reproduced, not refuted**: *Capricorn One* ran to t = 230 s through the onset band (215-235 s) with 0 NULs after the banner, 0 lost bytes, `uart_rx_overruns=0`, all windows complete. One session, one adapter. The row stays OPEN. |
| **R-LPROF-PRINT** | **no damaged capture**; measured volume 2-5 kB a window, 5.9 kB at most (§2). Stays OPEN as a watch item until a longer capture. |
| **R-LPROF-WARM** | `κ` is **1,169 / 1,412 / 2,521 cycles** a line (1.0 % / 1.4 % / 2.3 %), the Gate 1 estimate (0.85-1.0 %) is exceeded for the last two; stays OPEN (warm-loop lower bound). |
| **R-LPROF-POOL** | **confirmed**: the two *State of the Art* boots agree window by window (`D̄` to 5 cycles); a second boot does not average the spread down. |
| **R-LPROF-RESIDUAL** | **KEPT, extended by the L3 finding (owner R0538)**: the class split of a field's time differs between the profile and R0536's boundary reads by up to ± 0.25 % in *State of the Art*; the sum over classes closes to 1.05e-4. |
| **R-LPROF-INLINE, -HMODEL, -AUDIO, -COLD, -ATTRIB, -BESIDE, -OPAQUE** | unchanged. (`ρ⁴` of up to 0.89 sharpens R-LPROF-BESIDE and R-LPROF-COLD: the beside core is the weak point of the preview.) |
| **E-LPROF** | owner **passes to R0538 at the Gate 5 freeze** (ADR-0076). |

## 12. Deviations and findings, stated plainly

1. **The Gate 3 checker was wrong about the `D8` block and was amended at Gate 4** (§2). The amendment skips one named block shape; LT9 gained two cases. This edits a Gate 3 test file; stated in the commit, in the copies' headers and here.
2. **L3 failed as pre-declared** (§4.3) *[Gate 4 text; superseded: Francesco ruled "L3: a", §4.5, and the release froze at Gate 5; the rule was changed after the failing data was seen]*. The release was not frozen at Gate 4. The tolerance derivation of spec §6.5 (a lag of "a few hundred cycles") does not hold for *State of the Art*'s class-by-class sums; it holds for the other two titles and for the sum over classes.
3. **Captures ran past the sheet's stops** (§1); all complete; no finding.
4. **`lprof_sitting_rule.py` was written at Gate 4** (Gate 3 notes, deviation 4) and tested on a synthetic boot before the real captures. Its `--preview` section is not in the specification's file table; it is labelled everywhere "not the decision".
5. **The preview's `X̄` and `C` choices** (class 1, `X̄` = `xsv/lines`, `C` pooled per title) are R0537's reading of the spec's "from the same image's `bar:` fields"; alternatives (per-boundary `X`: 303-343, `+80-120` cycles on `T̄`) change no conclusion.
6. **Not seen by the session**: the picture and the audio of the four boots. Francesco's report did not mention them; the run sheet asked.

## 13. Acceptance (spec §7.3), as far as it goes

A1 (ADR ratified) met. A2-A6 (the structural check, the unit tests, OFF identity, R0535's rules, `verify`): Gate 3's, with §3 re-run (A2, A3 and the mutants; A4-A6 are unchanged since `88848b33`). A7 (run sheet and grammar tooling exist; each image's size and sha256 recorded; the masked disassembly equal) met.

**Gate 5 (2026-10-10), after the ruling "L3: a":** A8 is met under the amended L3: L1-L7 hold in all four boots (§4.5), the originals are committed with provenance, the tables are written, Y1-Y3 are marked. The Gate 4 text of this item, kept: *"A8 ... not met in full - L3 fails; the originals are committed with provenance, the tables are written, Y1-Y3 are marked. The release stays at Gate 4, pending Francesco's ruling on L3 (§4.4)."* [superseded].
