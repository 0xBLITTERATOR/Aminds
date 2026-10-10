# R0538 - Go/No-Go: the computation's specification (Gate 1, revision 2)

## Revision 2 - what changed, per condition

Applies the blind Gate 2 attempt 1 (`docs/gate2_blind_review_1.md`: PASS WITH CONDITIONS, C1-C5, M1-M7). The reviewer's independent recomputation matched every number of sections 2, 4 and 5 except V5's last digits (C3). Citations added or changed were re-opened on `main` at `cf54f747`.

| item | what changed in this specification |
|---|---|
| **C1** | 2.3 cites R0533 `gate0_research.md` section 2.7, lines 341-345 (the inference of 96,450 = 64.0 us x 1.507 GHz from R0375's PMU/wall pair), not "G0 2.4" (R0533's 2.4 is the FPU/SIMD enable). |
| **C2** | New 2.10: the departure from R0533 section 2.7 step 4 (median, p95, worst field cannot come from 5-second window means), and the margin stated as "at least 20.8 % of the line (26.2 % of `T`)" in section 5; the field-level exposure goes to ADR-0077 D4. |
| **C3** | Section 4, V5 row: **1.6514 / 0.3457 / 0.1966** (was 1.6513 / 0.3456 / 0.1965; the harness's own `window_rows` gives G(p50) = 1.651416, bar 1.305735; Gate 3's 5e-5 parity check would have failed a correct tool). Section 7: the mutation list is now a numbered table of **26 mutants**, each with the self-test that kills it, including the INCONCLUSIVE comparison (M19, M20), the as-received line (M26) and components 2, 4, 5, 6, 7 (M21-M25); the old text listed 17 (18 counting "delta removed from either condition" as two) and the brief and commit message said 16. ST4 and ST7 extended to kill them. |
| **C4** | The additions to the approved Q1 method are all marked in this file: preconditions (section 1), the tie-break (2.4), the per-title selector (2.4, R9), the printed variants and break-evens (sections 4, 5), the Q4-as-received line (2.8), the D4 glosses (ADR). ADR-0077's A-Q1 lists them (i)-(xi). |
| **C5** | ADR matter (DTP wording); nothing here. |
| **M1** | 2.3: the bar is the OFF-implied `S/96,450` (1.3057), not the literal status-line ratio of R0533 Q4 (1.3333); V3 and V4 print the literal one. |
| **M2** | 2.8 and R6: the verdict of R0533 Q4 *as received* (`delta` on the second condition only) is printed beside the Q1 rule. ST7 and M26 test it. |
| **M3** | 2.4 and R9: the per-title heaviest window is chosen by the **cycle-margin selector of 2.4 applied inside the title**. Gate 0's table used *Workbench 1.3* `t = 50` (heaviest by `S`); this selector gives `t = 30` (G 1.6464 against a bar of 1.1291, blind Gate 2). *State of the Art* `t = 90` (G 1.6853 against 1.2556) is the same under both. Gate 3's parity check for R9 compares against this selection. |
| **M4** | 2.6 row 8 cites `PLATFORM_INPUT_MILESTONE_STATE.md:128` and `docs/adr/0072-*:241`, not `SMP_SUBSTRATE_MILESTONE_STATE.md:199` ("RE-HOMED"). |
| **M5** | Section 8 and 9: the blind Gate 2's recomputation (review section 1) is an independent recomputation of the prototype and is citable in ADR D6; the second reader of the *tool* stays at Gate 4. |
| **M6, M7** | ADR matter (Alternatives 8; Amends rows 12, 13); nothing here. |

**Status 2026-10-10, Gate 1 revision 2 (Sonnet 5.5, `claude-sonnet-5-5`): DRAFT after the blind Gate 2 attempt 1, for Francesco's ratification of the method (A-Q1).** Nothing here is ratified. The *method* in it is the one Francesco approved at Q1 ("R0538: Q1 sì ...", 2026-10-10; `R0538_Go_No_Go.md`, "Francesco's answers"); his approval is of the method as Gate 0 stated it, **not** of this text and **not** of the decision. This file is the exact statement of that method as a computation; ADR-0077 (`docs/adr_0077.md`) is its decision-record form; where they differ, Gate 2 is to find it. No code is written at Gate 1: `tests/host/go_no_go.py` is Gate 3's.

Grades: **[read]** a cited text or capture value; **[computed]** arithmetic on [read] values by the Gate 1 prototype (see section 9); **[inferred]**; **[hypothesis]**. Every `file:line` below was opened.

## 0. What this computes, and what it does not

It computes, from the four committed K-LP captures of R0537 and from nothing else, `G = S / T` for the **heaviest phase** of the acceptance set, the bar `100/r = S / 96,450`, the uncertainty `delta` (eight components), the rule's verdict, and what is printed beside it. **It decides nothing**: its last lines are headed RECOMMENDATION; the decision is Francesco's, in words, at Gate 5 (ADR-0077, Decision). It reads no hardware, runs nothing on the board, touches no `src/`.

## 1. The inputs, exactly

| # | file (committed, `releases/R0537_Line_Profile/tests/target/`) | title (banner `disk=`) | sha256 [computed at `e8d361ec`] |
|---|---|---|---|
| 1 | `01-k-lp-sota-1.log` | *State of the Art* | `d0f3574b85b8353b19fe719ec530229771b3e2c00f7181ef1639ae0569975021` |
| 2 | `02-k-lp-sota-2.log` | *State of the Art* | `e182216da3480878976c5e4d05006b790612014e0961166ea7532051e83ca64f` |
| 3 | `03-k-lp-capricorn.log` | *Capricorn One* | `5f97eec2c801f22cc3df1711493c2da8fd24f51e240befbc9e0c1131727f1045` |
| 4 | `04-k-lp-wb13.log` | *Workbench 1.3* | `681c4ba0e4fe93a77bb703e55313fd50cd08490ac135db17ef1b7c974bad7394` |

These are the **committed copies**, which carry R0537's provenance header (the originals' hashes are in `releases/R0537_Line_Profile/docs/gate4_board_sitting.md`, table at line 11 onward; the copies differ from the originals by CRs and NULs removed, same file, line 40). The tool embeds the four expected hashes and the harness hashes below, and **refuses to produce a verdict (exit 3)** if any differs.

**Reused harness, imported, not copied** (the CLAUDE.md rule on reusing a harness): `releases/R0537_Line_Profile/tests/host/lprof_sitting_rule.py` (sha256 `f2bf0d85ae57829660aa3644f311f55ee397d5ccc74a29754d20b563d302f065`, last changed by `5b18064d`) and the `check_log_grammar.sh` it runs (`d6eb2f38439c1ed010964b48dae9229de5821743f1b2c5cc10423f2344dd42b7`). The tool loads it with `importlib` from a path computed from its own file (`python3 -I -B` puts neither the script's directory nor the working directory on `sys.path`). It uses, by name: `parse`, `judge`, `window_rows`, `means`, `csum`, `stall`, `pool_hist`, `TICK_CYC` (= 1507/54, `lprof_sitting_rule.py:33`), `BAR_CYC` (= 96,450, `:34`), `OFF`, `CL`. It **re-implements none of them.** The harness's own `--selftest` (7 cases) is run by the tool's `--selftest` first.

**Precondition (exit 1 if not met; an addition to what Francesco approved at Q1, ADR-0077 A-Q1 (iv)).** `judge(boots)` returns no failed rule L1-L7 for any of the four boots (the same gate as `lprof_sitting_rule.py` exit 0); each boot's `valid` list equals the predicate "status line in `use`, `t >= 30`, `late == fields`, `throttled == 0x00000000`" re-derived by the tool from `b["use"]` (a cross-check of the harness against its own documentation; `lprof_sitting_rule.py:279-280`); each title has at least 20 valid windows (L5); *State of the Art* has two boots (component 1 needs the pair). Counts on `main` [computed]: 32 + 33 valid windows (*State of the Art*, boots 1 and 2; 37 and 38 status lines), 22 (*Capricorn One*, 46), 35 (*Workbench 1.3*, 40): 122 windows in all.

## 2. Definitions

Notation: a *window* is one status line of a boot (5 s, `t >= 30`, valid); `w` ranges over the valid windows of the acceptance set (all four captures). Cycles are core cycles; `x_d` ticks are converted at `TICK_CYC` = 27.907 cycles.

### 2.1 Per-title pooling (as the harness's preview does)

For a title `tau` with boots `bs` (two for *State of the Art*, one for each other): over all valid windows of `bs`, line-weighted:
- `cpl_OFF^tau = sum(cpl_A * lines_A + cpl_B * lines_B) / sum(lines_A + lines_B)`; `cpl_1^tau` likewise for class 1;
- `Xbar^tau = sum(xsv_1) / sum(lines_1)`;
- `C^tau = cpl_1^tau - cpl_OFF^tau - Xbar^tau` (R0536 ADR-0075 D7.4's `C_k`; SPEC R0537 7.1 item 1).

### 2.2 Per-window quantities (from `window_rows(b, C^tau, Xbar^tau)`)

For the window `w` of boot `b`: `cplw`, `kappa = d_tot + spans * s_tot + merge / (lines_OFF / nf_OFF)` (the profile's own cost, `lprof_sitting_rule.py:519`), `S = cplw - kappa`, `Bbar` (OFF classes, corrected), `T^g(x) = Bbar + Xbar^tau + C^tau + Stall^g(x)`, `G^g(x) = S / T^g(x)`, `Tu^g(x)` (the "uT" caveat variant), for `g = 1..4` and `x` in {`x_d` p50, p99, max}. These are the harness's, unchanged (SPEC R0537 7.2, `releases/R0537_Line_Profile/specs/line_profile.md:1117-1138`).

### 2.3 The statistic, `r` and the bar (Q1: "G for grouping g4 at x = the window's x_d max"; "r from the OFF classes, net of kappa")

`G = S / T^4(max)` of the heaviest phase `H` (2.4). `r = 100 * 96,450 / S_H`; the bar `b = 100 / r = S_H / 96,450`. `G >= b` is `T^4(max) <= 96,450`, the real-time PAL line: 227 colour clocks at 3,546,895 Hz = 64.0 us, times the A72's 1.507 GHz (R0375's PMU/wall pair), the inference of R0533 `gate0_research.md` section 2.7 (lines 341-345), as used by R0537 SPEC 7.2. **The bar is the OFF-implied one, not the literal ratio of R0533 Q4**: Q4's words are "the heaviest phase's `ratio` at its reading"; read literally that is the status-line field (75, bar `100/75` = 1.3333), which carries the profile, the shadow and the print voids. `S/96,450` = 1.3057 is 0.028 *less* demanding; it follows R0536 Q4 (`r` re-read in the go/no-go image, net of `kappa`) and Francesco's Q1; the literal bar is printed beside it (V3, V4).

### 2.4 The heaviest phase (Q1: "the 5-second window of the acceptance set with the smallest margin to the bar")

`H` = the window (over all title/boot/`t`) minimising the **cycle margin** `m_c = 96,450 - T^4(max)`. Ties (never seen) go to the smaller `t`, then the earlier capture (an addition, A-Q1 (ii)). **The per-title heaviest window** that R9 prints is chosen by the same cycle-margin selector restricted to the title's valid windows (an addition, A-Q1 (ix)). The tool also computes the **G margin** `m_G = G^4(max) - S / 96,450` and the window that minimises it; **if the two windows differ, the report says so in a line headed SELECTOR DISAGREEMENT and prints the whole rule for both**; the recommendation then states that the method is silent and Francesco is asked (it cannot be resolved by the session). On `main` both select *Capricorn One*, `t = 195 s`, boot 3 [computed]. The 5 smallest `m_c` are printed (Capricorn `t = 195, 185, 190, 200`, *State of the Art* `t = 90`).

### 2.5 The conversion `dG`

`dG(Delta) = G - S_H / (T_H + Delta)`: the fall of `G` when the line `T = T^4_H(max)` is raised by `Delta` cycles a line. Components 3 and 5-8 are cycle quantities converted by `dG`; 1, 2 and 4 are already differences of `G`.

### 2.6 The eight components of `delta` (each defined by what it measures; sources are the captures)

| # | name | definition | prototype value [computed] | Gate 0 (G0 3) |
|---|---|---|---|---|
| 1 | boot-to-boot | `rho = max over t present in both State of the Art boots of |G_a(t) - G_b(t)| / ((G_a(t) + G_b(t)) / 2)`, `G = G^4(max)` of each boot's window under `C^tau` pooled over both boots; `c1 = rho * G_H` (32 matched windows). A relative bound, applied to every title | rho 1.171 %; **0.01930** | 1.17 % -> 0.0193 |
| 2 | A/A half-sample | for each valid window `w` of `H`'s title (all its boots): `G_A(w)`, `G_B(w)` from class A alone, class B alone: `S_k = cpl_k - kappa_k`, `kappa_k = d_tot + spans_k * s_tot + merge / (lines_k / nf_k)`, `Bbar_k` of the class, the **same** `e^4` histogram of the OFF pool and the same `C^tau`, `Xbar^tau`, `x = x_d max`; `c2 = max_w |G_A - G_B| / 2` | **0.00301** | 0.0030 |
| 3 | `C` | `sigma_C` = the **population** standard deviation, over `H`'s title's valid windows, of the window's own `C_w = cpl_1,w - cplw - xsv_1,w / lines_1,w`; `c3 = dG(2 * sigma_C)` | `sigma_C` 455.1 cycles; **0.01939** | sd 455 -> 910 -> 0.0194 |
| 4 | `x_d` choice | `c4 = |G^4_H(p50) - G^4_H(max)|` | **0.00369** | 0.0037 |
| 5 | `cal` | `c5 = dG((max s_in - min s_in) * spans_H)`, `s_in` the three printed values of `H`'s boot's `[LP] cal` (76/84/85), `spans_H` that window's OFF mean spans a line | spans 6.061; 54.5 cycles; **0.00118** | "~5.3 spans", 48 cycles, 0.0010 (see 2.7) |
| 6 | class-split residual | `eps = max over ALL valid windows of the acceptance set of |sum_{k in A,B}(I_k + D_k) - sum_{k in A,B} cpl_k * lines_k| / sum_{k in A,B} lines_k` (cycles a line; the OFF-pool closure error, raw `i` and `d` as `l3_window` uses them, `lprof_sitting_rule.py:211-224`); `c6 = dG(eps)` | eps 133.7 (*State of the Art* boot 1, `t = 180`; 132.9 boot 2; 1.9 and 1.9 in the other two titles); **0.00288** | 134 -> 0.0029 |
| 7 | bin and tick grain | `c7 = dG(64 + TICK_CYC)` (half a 128-cycle `e` bin; one 18.5 ns tick) | 91.9 cycles; **0.00198** | 92 -> 0.0020 |
| 8 | scale allowance | `c8 = dG(0.063 * T_H)`: 6.3 % of the line, the size of R-LAYOUT-LOTTERY ("about 6.3 % between images of one source, carried by branch mispredictions", the live row `PLATFORM_INPUT_MILESTONE_STATE.md:128`; R0460's attribution "UNDETERMINED by its own rule", `docs/adr/0072-*:241`; `SMP_SUBSTRATE_MILESTONE_STATE.md:199` only says "RE-HOMED"), taken as the size of "different code around the measured code" for what no capture can bound (R-LPROF-OPAQUE, R-LPROF-WARM, the bar constant's 1-5 %: G0 1 Family B). **A hypothesis as a size**; the sign of the true effect on `G` is not known for the opaque calls | 4,815 cycles; **0.09765** | 0.0977 |

**The combination (approved, Q1):** `delta_stat = c1 + ... + c7` (linear); `delta_quad = sqrt(c1^2 + ... + c7^2)` (printed, not used); `delta = delta_stat + c8`. Prototype: `delta_stat` **0.05142**, `delta_quad` 0.02801, **`delta` 0.14907**.

### 2.7 Differences between the prototype and Gate 0's printed components, and why

Two, both small, both resolved toward the definition rather than toward Gate 0's number: (i) component 3 uses the **population** sd (455.1; the 22 windows are the whole phase set, not a sample), which reproduces Gate 0's 455; the sample sd is 465.8 and would give 0.01984; (ii) component 5 uses the **window's own** span count (6.061), where Gate 0 wrote "~5.3" (a title-level figure); 0.00118 against 0.0010. `delta` is 0.14907 here against Gate 0's 0.149 (rounded); nothing about the verdict moves. **Gate 2 should choose the sd convention knowingly**; the population sd is the one fixed here.

### 2.8 The rule (Q1, as Francesco approved it; `delta` on both conditions)

`GO` iff `G - delta >= b` **and** `G - delta > 1`; otherwise `NO-GO`. Equality: `G - delta == b` is GO (`>=`), `G - delta == 1` is NO-GO (`>`). Floating-point: no tolerance; the comparison is made on the values as computed (Python floats) and the two margins `G - delta - b`, `G - delta - 1` are printed so that a margin of a few ulps would be visible.

**R0533 Q4 as received, printed beside it (R6; an addition, A-Q1 (vii)).** `GO (as received)` iff `G >= b` **and** `G > 1 + delta`; `delta` on the second condition only. It differs from the rule above only for `G - b` in `[0, delta)` (then the as-received line says GO and the Q1 rule NO-GO), the zone the flag below marks. On `main` both say GO.

**The within-`delta` flag.** If `|G - b| < delta` the report prints **INCONCLUSIVE: G lies within delta of the bar**, the verdict being NO-GO (the rule is not met) and the sentence "R0537 Q4: the write side (R-BAR-WRITESIDE) is measured when G lies within delta of the bar; the decision waits for Francesco". The flag is an addition of this specification to nothing Francesco approved except the Gate 0 validation expectation "a `delta` as large as the margin says inconclusive" and R0537's Q4 "no, unless within `delta`"; ADR-0077 D3 names it. On `main`: margin 0.342, `delta` 0.149: not flagged.

### 2.9 What is printed beside the verdict (Q1, Q5)

`g1`: `G^1_H(max)`, and `uT`: `S_H / Tu^1_H(max)` (the spans that stay on core 0, the honest intermediate state); the **window-ratio bar** `100 / ratio_H` (the status line's `ratio`, 75 for the heaviest window; 1.333); and, **as context only**, the line against the Frozen Reference's last `ratio` reading, 95 (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:47-50`, R0499-OQ1; another image and day, **stale**): `T_ref = 100 * 96,450 / 95 = 101,526` cycles; `T_ref / T_H`. Fixed sentences (S1-S4) close the report: S1 `G` is composed from a serial profile, a sleeping shadow and a lockstep model, not measured on a running parallel machine; S2 the baseline is the scanline machine's own serial line; S3 an intermediate release that moves only presentation (or any part short of the g4 endpoint) will not clear the bar by itself, and that is not a failure (Q5); S4 the unmeasured items (cold caches, a busy beside core, the clock under two busy cores, the write side) are unmeasured.

### 2.10 A departure from R0533 section 2.7 step 4

R0533 `gate0_research.md:386-388` asks for `G` per phase "(median and p95 per phase, plus the heavy phase's worst field)". The captures hold **5-second window means only**; no median, p95 or worst field of `T` over fields exists in them, and this computation does not produce one. Its `G` and `T` are window means with `x_d` at the window's maximum on every line (a conservative stand-in for the tail, not a quantile). The field-level distribution is **unmeasured here** and is asked of the tripwire (ADR-0077 D4, Context 8).

## 3. The report (deterministic text on stdout)

Sections in this order; no timestamp, no absolute path (basenames only), fixed float formats (`%.4f` for `G`/bars/components, `%.1f` for cycles), sorted iteration:

- **R1 header**: tool name, spec revision, the harness and capture hashes with OK/MISMATCH, the harness self-test result, L1-L7 per boot (HOLDS/FAILS), the valid-window counts.
- **R2 per-window table** (122 rows): title, boot, `t`, `ratio`, `S`, `T^4(max)`, `G^4(max)`, `m_c`, `m_G` - the evidence for 2.4.
- **R3 the heaviest phase**: the 5 smallest margins, `H`, the selector agreement line.
- **R4 the statistic**: `S`, `kappa`, `cpl_OFF`, `B`, `X`, `C`, `x_d max`, `Stall`, `T`, `G`, `r`, bar.
- **R5 `delta`**: the eight components with their inputs, `delta_stat`, `delta_quad`, `delta`.
- **R6 the rule**: the two conditions with their margins, the verdict, the within-`delta` flag, and the verdict of R0533 Q4 as received (2.8).
- **R7 beside the verdict**: 2.9.
- **R8 robustness** (printed, not judged), 4.
- **R9 context**: per-title heaviest windows (selected by 2.4's cycle-margin selector inside each title; `Workbench 1.3` `t = 30`, not Gate 0's `t = 50`) with their own `delta` (components 2-5 from their title, 1 and 6 as for `H`), title means, windows over the bar for g1/g4 at p50/p99/max (0 of 122 on `main` [computed]), the break-evens (5).
- **R10 RECOMMENDATION** (never "decision"): GO or NO-GO per 2.8 with the INCONCLUSIVE flag; the fixed sentences S1-S4; "The decision is Francesco's, in his words (ADR-0077)".

## 4. Robustness variants (G0 4.4; printed, none of them the verdict; an addition to the approved Q1 list, A-Q1 (v))

Each prints `G`, the bar used, `G - bar`, `G - delta - bar` for `H`. Prototype values [computed]:

| V | variant | `G` | bar | `G - bar` | `G - delta - bar` |
|---|---|---|---|---|---|
| V0 | headline (g4, `x` max) | 1.6477 | 1.3057 | 0.3420 | 0.1929 |
| V1 | g1, `x` max | 1.6558 | 1.3057 | 0.3501 | 0.2010 |
| V2 | `uT` of g1 | 1.5489 | 1.3057 | 0.2432 | 0.0941 |
| V3 | bar from the window `ratio` (75; 1.3333) | 1.6477 | 1.3333 | 0.3144 | 0.1653 |
| V4 | `uT` of g1 and the window-ratio bar | 1.5489 | 1.3333 | 0.2156 | 0.0665 |
| V5 | `x` = p50 | 1.6514 | 1.3057 | 0.3457 | 0.1966 |
| V6 | `C` from class 3 (`C_3` 342.8 against `C_1` 234.1; `X` as class 1) | 1.6455 | 1.3057 | 0.3398 | 0.1907 |
| V7 | `C` and `X` both from class 3 (`X_3` 535.7) | 1.6406 | 1.3057 | 0.3348 | 0.1858 |
| V8 | `delta` = 0 | 1.6477 | 1.3057 | 0.3420 | 0.3420 |
| V9 | `delta` = the margin (the write-side trigger point) | 1.6477 | 1.3057 | 0.3420 | 0.0000 |

(Gate 0 §4.4 printed V4's last cell as 0.067 and V6's `G` as 1.645 at its rounding of `delta` to 0.149 and of `G`; the prototype's are the unrounded.) `C_3^tau` and `X_3^tau` are pooled as 2.1 with class 3 in place of class 1. V9 needs no computation beyond the margin; it shows where the trigger would fire.

## 5. Break-evens (context; the exact one is a bound)

On `H`, g4, `x` max:
- **Slack** `96,450 - T_H` = 20,018.5 cycles = 26.19 % of `T_H` and 20.76 % of the 96,450-cycle line [computed; confirmed by the blind Gate 2]: every window of the acceptance set clears "by at least 20.8 % of the line (26.2 % of `T`)", not "21 % or more". Any set of unmodelled costs adding less than this to the bus line, `C`, `X` or the beside core leaves `T` under the bar: the stall term satisfies `max(0, e + s + x - C) <= max(0, e + x - C) + s` (G0 5.1) [inferred, exact as a lower bound].
- **`C` break-even**: `C*` with `T(C*) = 96,450`, `T` recomputed with `Stall(x, C)`; bisection on `[C^tau, 96,450]` (`T` is nondecreasing in `C`: `dT/dC = 1 - frac(e + x > C) >= 0`): `C*` = 20,625 cycles (x88.1) [computed; reproduces G0 5.1; the naive `C + slack` = 20,253 ignores the stall's fall with `C` and is **not** the definition].
- **Beside-core break-even** (approximate, marked so): a shift `s` added to every `e` of the window's `e^4` histogram (bins at midpoint, overflow through its sum, the underflow bin as a point mass at its mean `-us/un`, an approximation the exact bound above brackets), solved by bisection on `T(s) = 96,450`; reported as `s*` and `(Y^4 + s*)/Y^4`: **42,844 cycles, x1.85** [computed; reproduces G0 5.1].
- **`x_d` break-even**: `T(x)` at `x = 8,192` (the formula's validity limit, SPEC R0537 7.2, `line_profile.md:1133`): `T(8192)` = 76,804 [computed] < 96,450: **no root within the formula's validity** (G0 5.1's "none below 200 k" is not used: beyond 8,192 the underflow bin's 0 is no longer exact).

## 6. The tool and its interface (Gate 3 writes it)

`releases/R0538_Go_No_Go/tests/host/go_no_go.py`, Python 3 standard library only, run as `python3 -I -B`.

```
go_no_go.py --selftest                 # synthetic cases (section 7); exit 0 / 1
go_no_go.py LOG1 LOG2 LOG3 LOG4        # the four captures in the order of section 1; report on stdout
```
Exit codes: **0** the report is complete (whatever the verdict: a GO must never be a green exit); **1** a precondition fails (L1-L7, window predicate, counts, a self-test failure); **2** usage; **3** a hash mismatch (captures or harness). It writes no file.

Outline (functions): `load_harness()` (importlib, hash-checked); `check_inputs(paths)` (names, hashes, exit 3); `boots_of(paths)` (parse, judge, precondition); `valid_windows(b)`; `pool_title(bs)` -> `C^tau`, `Xbar^tau`, class-3 pools; `windows(boots)` -> list of records (title, boot, `t`, the harness's `window_rows` dict, `m_c`, `m_G`); `heaviest(records)` -> `H`, selectors, agreement; `dG(S, T, Delta)`; `components(records, H, boots)` -> `c1..c8` with inputs; `decide(G, delta, bar)` -> (verdict, margin1, margin2, within); `variants(...)`; `breakevens(...)`; `report(...)`.

## 7. Self-tests (`--selftest`; synthetic data in the harness's own parsed shape, no capture)

A synthetic boot is built in memory in the structure `parse` returns (`title`, `c`, `use`, `win`, `valid`, per window `bar`, `lp`, `e`, `ratio`), through a builder with closed-form answers: all `e` mass in the underflow bin (so `Stall = 0` and `T = Bbar + Xbar + C`), `P = R = H = 0` and `d_tot = d_in` (so `kappa = d_tot`, `Bbar = I`), exact closure, identical windows, identical classes A and B, equal `s_in`, `x_d` p50 = max: then every component but 7 and 8 is exactly 0 and `delta = dG(64 + TICK_CYC) + dG(0.063 T)` has a closed form the test computes independently.

| ST | case | must show |
|---|---|---|
| ST1 | `decide` at exact values: `G - delta == b` (both exactly representable) | GO; `G - delta == 1` with `b < 1`: NO-GO; `G - delta` one ulp each side of each |
| ST2 | `dG(0) == 0`; `dG` monotone; `G - dG(Delta) == S / (T + Delta)` | identity |
| ST3 | synthetic GO: `S = 130,000`, `T = 70,000` | verdict GO; `G = 130,000 / 70,000`; `delta` equals the closed form; heaviest = the intended window |
| ST4 | synthetic clear NO-GO: `S = 130,000`, `T = 100,000` (`G = 1.3 < b = 1.348`) | NO-GO, not flagged inconclusive; the process exits 0 |
| ST5 | the second condition binds: `S = 90,000` (`b = 0.933`), `T = 85,000` | the first condition holds, `G - delta <= 1`: NO-GO; the report names the second |
| ST6 | boundary through the whole pipeline: bisect `T*` with `G - delta = b` (using the independent closed form), then `T*(1 - 1e-6)` and `T*(1 + 1e-6)` | GO then NO-GO |
| ST7 | the within-`delta` flag: `G` between `b` and `b + delta_stat`; between `b + delta_stat` and `b + delta`; and `G - b` exactly `delta` | NO-GO + INCONCLUSIVE in the first two; GO without the flag in the third; in the zone `[b, b + delta)` the as-received line (2.8) says GO and the Q1 rule NO-GO |
| ST8 | validity: a boot whose `win` holds an invalid window (`late != fields`) and one with `t = 25`, each with an extreme `T` that would be the heaviest | neither is read; `H` is the valid one |
| ST9 | selector: three windows of three titles, one chosen by cycles and another by `G`-margin (e.g. `S = 100,000, T = 94,000` against `S = 60,000, T = 93,000`) | SELECTOR DISAGREEMENT printed; cycles pick is `H` |
| ST10 | components in isolation: one input perturbed at a time on the synthetic (a second *State of the Art* boot with `B` +1 %; `C_w` alternating +-100; `x_d` p50 < max with a non-empty stall; `s_in` 70/80/90; a closure error of 50 cycles on one window; class A against B) | each of `c1`..`c6` equals its closed form; the others stay 0 |
| ST11 | pooling and the pair: *State of the Art* with one boot only | exit 1 (component 1 is undefined) |
| ST12 | hash check: a copy of a capture with one byte changed (written to a temp file by the test) | exit 3, no verdict |
| ST13 | determinism: the report of ST3 twice | byte-identical |
| ST14 | the report never contains the word DECISION as a verdict, and ends with the RECOMMENDATION block and S1-S4 | text check |

**Gate 3 also runs** (not part of `--selftest`): a **parity check** of the four-capture run against the section 2/4/5 values of this file (a tolerance of 5e-5 on `G`, bars and components; the verdict is *not* asserted in advance), the harness's `--preview` on the same four captures for the decisive window (1.648 / 76,432 / 20,018), and a **mutation run** (`mutate_go_no_go.sh`, R0537's style): each of the **26 mutants** of the table below must be killed by `--selftest`, by the test named.

**The mutants** (revision 2; the old text listed 17 in a sentence, 18 if "delta removed from either condition" counts as two, and was missing the rows M19-M26):

| # | mutant | killed by |
|---|---|---|
| M01 | `>=` to `>` on the first condition | ST1 (equality), ST6 |
| M02 | `>` to `>=` on the second condition | ST1 |
| M03 | `delta` removed from the first condition | ST7, ST6 |
| M04 | `delta` removed from the second condition | ST5 |
| M05 | `delta` on the second only (the old Q4 form) | ST7 (the zone `[b, b+delta)`) |
| M06 | linear sum to quadrature | ST3 (closed form of `delta`) |
| M07 | component 8 dropped | ST3 |
| M08 | `c3` with the sample sd | ST10 (`C_w` alternating +-100) |
| M09 | `c1` over the title's windows instead of the matched pair | ST10 (second boot `B` +1 %), ST11 |
| M10 | `x` p50 for max | ST10 (p50 < max with a non-empty stall) |
| M11 | `g1` for `g4` | ST10 (stall case; the synthetic's `Y^g` differ by group) |
| M12 | selector by `G`-margin | ST9 |
| M13 | validity predicate weakened (`t >= 5`) | ST8 |
| M14 | `late == fields` dropped | ST8 |
| M15 | `96,450` altered | ST3, ST4, ST6 |
| M16 | `S` without `kappa` | ST3 (`kappa = d_tot` is non-zero) |
| M17 | hash check removed | ST12 |
| M18 | exit status of a NO-GO changed to 1 | ST4 (asserts exit 0 on NO-GO) |
| M19 | INCONCLUSIVE comparison `<` to `<=` | ST7 (`G - b` exactly `delta`: GO, no flag) |
| M20 | INCONCLUSIVE threshold `delta_stat` instead of `delta` | ST7 (`G - b` between `delta_stat` and `delta`) |
| M21 | component 2 (A/A) dropped | ST10 (class A against B) |
| M22 | component 4 (`x_d` choice) dropped | ST10 |
| M23 | component 5 (`cal`) dropped | ST10 (`s_in` 70/80/90) |
| M24 | component 6 (closure residual) dropped | ST10 (a 50-cycle closure error) |
| M25 | component 7 (grain) dropped | ST3 (the closed form includes `dG(64 + TICK_CYC)`) |
| M26 | the as-received line (2.8) computed with the Q1 rule | ST7 (the zone where they differ) |

## 8. How the gates use it

- **Gate 2 (blind):** reads this file, ADR-0077 and the Gate 0 record; re-derives by hand or by its own script, from `lprof_sitting_rule.py --preview` and the definitions of 2.6, the section 2/4 numbers. The reviewer is given the prototype's table (section 2.6, 4, 5) **as a claim to check, not as evidence**. Francesco then ratifies the method (ADR-0077 D1-D3) before the tool is run on the record.
- **Gate 3:** writes the tool and its tests in this release's `tests/host/`; runs `--selftest`, the parity check, the preview comparison and the mutation run; **the Gate 3 run on the real captures is a rehearsal, not the record**; no verdict is written into any document at Gate 3.
- **Gate 4:** the official run: `python3 -I -B tests/host/go_no_go.py <the four captures> > docs/gate4_computation_output.txt`; `sha256sum` of the output; `docs/gate4_computation.md` quotes it and sets the verdict and the limits beside Gate 0's; a **second reader** (a fresh session, blind to the verdict) re-runs the committed tool and `diff`s the output (empty); the tool's output, not a transcription, carries every number. *(Gate 0 and the Release Document's validation expectations placed the second reader's re-run at Gate 2; the tool does not exist at Gate 2, so it is moved to Gate 4 here; Gate 2's reader checks the method and the prototype's numbers by his own computation; attempt 1 did so, `docs/gate2_blind_review_1.md` section 1, and that recomputation is citable in ADR-0077 D6 as an independent recomputation of the prototype, **not** as the tool's second reader.)*
- **Gate 5:** Francesco's decision, verbatim (ADR-0077, Decision), the annotations, the ledger.

## 9. The prototype, and what it establishes

`go_no_go_proto.py` in the Gate 1 session's scratchpad (`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/`; **not committed, not evidence**; ~170 lines over the harness, run as `python3 -I -B`) reproduced on `main` at `e8d361ec` [computed]: the heaviest phase *Capricorn One* `t = 195 s` by both selectors; `S` 125,938.1, `T` 76,431.5, `G` 1.6477, bar 1.3057, margin 0.3420 (20,018.5 cycles), g1 1.6558, `uT` 1.5489; the section 2.6 components; `delta_stat` 0.05142 (0.02801 in quadrature), `delta` 0.14907; `G - delta` 1.4986 against the bar 1.3057 and against 1; the section 4 table; the five smallest margins (20,018.5; 20,250.8; 20,294.6; 22,811.2; 24,591.8 cycles); 0 of 65, 22, 35 windows over the bar at g4 `x` max; the beside-core break-even (42,844 cycles, x1.85). These match Gate 0's printed figures to their rounding except the two in 2.7. **The official computation is Gate 4's**, by the committed tool, re-run by a second reader.

## 10. Acceptance criteria (Gate 3/4)

- **AC1** `--selftest` passes ST1-ST14 and the harness's own self-test; **AC2** the mutation run kills every one of the 26 mutants of section 7; **AC3** the parity check holds; **AC4** the tool reproduces the harness `--preview`'s decisive-window numbers; **AC5** the four captures' and the harness's hashes are checked and recorded; **AC6** the output is deterministic (two runs `diff` empty) and a second reader's run `diff`s empty; **AC7** no file outside `releases/R0538_Go_No_Go/` is changed by Gates 1-4 (the main tree's `src/`, `include/`, `tests/`, `tools/`, `docs/adr/` untouched until Gate 5's ratification commit); **AC8** the report's R10 carries a recommendation and no decision; **AC9** the host `verify` pipeline and `check_reference_frozen.sh` are unaffected (nothing outside the release folder changes).

## 11. What could not be verified at Gate 1

1. The prototype's numbers were independently recomputed by the blind Gate 2 (attempt 1, with its own script, from SPEC 2.1-2.6 and R0537's `parse`/`judge`); the committed tool does not exist and has no second reader yet. 2. The population-versus-sample sd and the span count of component 5 are choices (2.7). 3. "Strict barrier, stall exact given `e`" (G0 5.2) is the Gate 0 author's reading of Manifest 13.5/17.3 and the committed formula; it is for Gate 2. 4. R-PROBE-L2CTL (`L2ECTLR_EL1`, `L2ACTLR_EL1` not read; `SMP_SUBSTRATE_MILESTONE_STATE.md:150`, owner "R0536/R0538 Gate 0") was not addressed by Gate 0; it is carried in ADR-0077's Register. 5. Section 5's `T(8192)` is the prototype's; the tool prints its own.
