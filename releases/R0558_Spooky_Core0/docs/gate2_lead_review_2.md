# R0558 - Gate 2, Architecture Review, attempt 2: the governor's lead, revision 2 (options (a), (c'), (b))

- **Reviewer:** the `gate-architecture-review` subagent, blind (it wrote neither the draft nor review 1). It ran on **Opus 5.5 (`claude-opus-5-5`)**, the frontmatter default. The Machine Timing override does not apply, because that phase closed 2026-08-24. Effort was not set by this subagent. The user-level `~/.claude/settings.json` has no `effortLevel`, `model` or `fallbackModel` key today (review 1 recorded `high`), and the repository's `.claude/settings.json` holds only `permissions`.
- **Under review** (branch `r0558-gate0`, head `89c3d65d`): `docs/adr_lead_draft.md` revision 2 (last changed `a663afc9`); Parte 2 of `docs/domande_ratifica.md` (`05bf3db6`); `docs/research/r0558_core0/gate0_findings.md` section 14; `evidence/lead_equivalence_sim.py` and `.out`; review 1 (`docs/gate2_lead_review_1.md`).
- **Read:** CLAUDE.md; Manifest v2.2 sections 4.4, 6.5, 7.5, 17.7 and 17; ADR-0052 (D1, A1, the refused A2), ADR-0056 (D8 and A3.5), ADR-0057 D1, ADR-0068, ADR-0082 (D1, D2, CD1-CD7); R0489's `audio_status_window.md`; `main.c` (the governor at `:1255-1273` and `:1501-1539`, the `aw:` block at `:2389-2423`); `am_audio_rpi4.c:770-811`; `am_audio_rs_window.{c,h}`; `uart0.c:83-213`; `tests/check_cores_default.sh`; `tests/r0542_frozen_view.py`; `tests/check_smp_barrier.sh`; `tests/check_cores_log_grammar.sh`; R0540's `check_reference_grammar.sh`; R0546's `old_grammars_on_flip.sh`; the R0558 Release Document; rule L in `SIMD_PATHS_MILESTONE_STATE.md:267`.
- **Built or run** (no board run; scratch under `/home/francesco/aminds-build/r0558-g2m-*`):
  1. The simulation, with a counter added for runs it skips: `mismatches 0 skipped 0`.
  2. A parser of `aw:` over the 17 committed R0553-R0557 captures.
  3. A mutation: one unconditional ` late5=` token added to `main.c`'s `aw:` block in a `git archive` copy, then `check_smp_barrier.sh`, `check_smp_flip.sh` and `check_smp_release.sh` run with their run steps skipped.
- **Authority:** this is a recommendation to Francesco. It does not pass the release past Gate 2.

## Verdict

**BLOCKED.** The two blocks are about what Parte 2 asks him. Neither concerns the analysis, which is now correct.

Revision 2 discharges review 1's findings (table below). The equivalence is stated honestly. The false premise is withdrawn plainly, in English and in Italian.

What blocks:

- **B1.** The recommended option (c') adds firmware to obtain a reading that every capture since R0489 already carries. `late_T = 0` holds exactly when `lead_min_us >= -T`. The Smallest Correct Change (6.5) is a reading-only option that is not offered, and the Italian page tells him the reading needs the image to print more.
- **B2.** The page proposes choosing `T` when the capture is read. That contradicts the project's pre-declared reading discipline. It also offers a `T` (10 ms) the proposed ladder cannot print.

Both are fixes to the text. If he chooses (a), its mechanism needs no further architecture work beyond the omissions in C6.

## Review 1's findings: discharged?

| Review 1 | Required | Revision 2 | Status |
|---|---|---|---|
| B1 (1) | the equivalence written into Context and the Alternatives | `adr_lead_draft.md:8-36`; the old L2-L4 and Alternatives 2 and 6 are gone, their claims withdrawn at `:10` | **discharged** |
| B1 (2) | the question again, with (a), (c), (c') and (b) | (a), (c') and (b) at `:40-51`, Italian `:41-45`; (c), which restates `late` itself, is dropped without a reason | discharged, see N9 |
| B1 (3) | each option says the picture and sound are unchanged in steady state | `:38`, `:46`; Italian `:38` | **discharged** |
| C2 | the controller servos the fill; the transient (277 pairs, +0.27 %, tau 1.85 s); no saturation | `:65`. Rechecked: 5 ms x 55,441.5 /s = 277 pairs; x 41/64 = 177; 65,536 / (41/64 x 55,441.5) = 1.845 s | **discharged** |
| C3 | input stamped at the line; latency unchanged on average; H unaffected | `:67` | **discharged** |
| C4 | CD7, the cache trap, witnesses | `:69` (EXEMPT, FATAL refusal, ` gov-headroom=`) | discharged for (a); two layers missing (C6) |
| C5 | B1's property as the assertion; controller check; C4 tests; rename; objdump identity | `:71` | **discharged** |
| C6 | 5 ms "his" withdrawn; the 1.4-3.5 ms cannot size `L`; re-size from S1 | `:55-59`, `:73` | discharged; the perceptual bound that replaced it is wrong (C3 below) |
| N7 | 33 windows, five at t = 30-50, the 16 | `:34`; Gate 0 `:282` | **discharged**. Reproduced: 74 windows, 33 late, 3,972 late fields, the same 16 |
| N8 | one sentence on the catch-up sprint | `:65`, last sentence | **discharged** |

## Findings

### B1 - BLOCKING. Rule L at any threshold `T` is already readable from `lead_min_us`. Option (c') is not the smallest change, and the Italian page misstates its cost

**The identity.** Every paced field feeds the status window once (`am_audio_rs_window.c:114-131`):

- `sw.lead_min_us` is the minimum of the paced leads;
- `sw.late` counts the paced leads with `lead_us < 0`;
- `lead_n` counts the paced fields.

Both are printed on every status line (`main.c:2410-2422`). Hence, for any `T >= 0`:

> `late_T = #(lead_us < -T) = 0`  **holds exactly when**  `lead_n = 0` **or** `lead_min_us >= -T`.

Rule L's verdict is per window: `late_T = 0` in every window. It needs no count, only the minimum, and the minimum is already printed.

**Checked on the evidence.** The strict case, `late = 0` exactly when `lead_min_us >= 0` (or `none`), holds in **every window of all 17 committed captures** (R0553-R0557: F, H, K and K all-P; 0 violations).

The draft says as much without drawing the conclusion. At `:34` it says "no simulation is needed, it is a threshold on today's instrument". Review 1 (N7) said the same.

**What this means for the options.**

- **(c0), reading only.** Rule L is restated on `lead_min_us >= -T`: "no field more than `T` late". It has every property the draft claims for (c'), and more:
  - no image changes;
  - no layout draw (C4 d);
  - no frozen-check layer (C4 a);
  - no grammar impact (C4 b);
  - no R0489 spec amendment;
  - it applies retroactively to every capture since R0489, so he can see now what each `T` would have said.
- **(c').** The ladder adds one thing: *how many* fields in a failing window exceed `T`. That is diagnostic magnitude, not the verdict. The strict `late` beside `lead_min_us` already bounds it (`late_T <= late`).

**Retroactive reading** (my parser; windows failing `late_T = 0`):

| capture | strict | T = 1 ms | T = 5 ms | T = 20 ms |
|---|---|---|---|---|
| R0555 F, *Spooky Town* | 33 | 23 | **6** (t = 30-50, 120) | 6 |
| R0557 F, *Spooky Town* | 33 | 24 | **17** (t = 30-50, 120, 300-350) | 16 (t = 300 passes: -13.6 ms) |

**What is wrong on the page.**
- Italian `domande_ratifica.md:39`: "basta che la riga `aw:` stampi **anche** quanti campi..." It does not need to.
- `:42`: "(c') ... Costa: tutte le immagini stampano qualche carattere in più". That cost buys nothing rule L needs.
- Draft `:48` and `:51`: "R0489's tests ... every Kickstart image's bytes change" is put forward as the price of the reading.

**Required before re-attempt:**
1. Add (c0) to the draft's table and to L-Q1, with the identity and the table above.
2. Recommend (c0), unless the draft argues why the per-field counts are needed for a decision. If it does, (c') becomes a separate, optional diagnostic, and C4 applies to it.

### B2 - BLOCKING. `T` must be fixed before the sitting, and the offered values must be readable

**Choosing `T` after the reading.** Draft `:58` says the ladder is printed "so that `T` is chosen **when the capture is read**". The Italian L-Q2 (a) says (`:49`): "così puoi cambiare T **quando leggiamo la cattura**". A threshold chosen after the data is seen is fitted to the data. The house discipline is the opposite:

- ADR-0056 D8 is *"Instruments, and the pre-declared Gate 4 reading"* (`0056-audio-dma-delivery.md:467`, `:523`);
- ADR-0057 D4 is *"The matrix and the pre-declared reading"* (`0057-image-layout-policy.md:204`);
- R-SPEED-SPOOKY says how "ogni frame" is read, "and that rule is put to him before the sitting" (`SIMD_PATHS_MILESTONE_STATE.md:267`).

This matters most here, because the relaxation is his acceptance criterion for the title.

**An offered value the ladder cannot print.** L-Q2 (b) offers `T` = 10 ms (`:50`), and the draft calls 4 ms or 10 ms "as defensible as 5" (`:58`). The ladder prints 1, 5 and 20 only (`:77`). Under (c') a choice of 10 cannot be read. Under (c0) every `T` can, which is one more reason for B1.

**Required:**
1. `T` is fixed by his words before the next *Spooky Town* sitting and stated in the rule.
2. Other rungs, if printed, are labelled report-only.
3. Changing `T` after a capture is a new ratification, recorded as a change of the rule, not as a reading.
4. The offered values are values the chosen instrument can read.

### C3 - CHANGE. The perceptual statements in "The threshold `T`" are wrong in kind; and his own ear reports are omitted

**1. The pitch figure is a peak transient, not a steady effect.** Draft `:57` and Italian `:48` give "about 0.19 % of pitch for 3.5 ms, 0.27 % for 5 ms ... for the seconds a deficit lasts" ("per i secondi che dura").

The controller servos the fill to the equilibrium where the step equals the machine's speed (`am_audio_rpi4.c:777-788`, and the comment at `:778-785`). So:

- **A static deficit** (no drift) has **no** steady pitch effect. This is the draft's own B1 argument at `:30`: "the audio controller brings the queue back to the same fill".
- **A deficit `d` that appears faster than tau** dips the step by at most 41/64 x 55.44 d / 65,536, which then decays with tau = 1.85 s, whether or not the deficit persists.
- **A drift** gives a pitch deviation equal to the drift rate for as long as it lasts. The credits' 1.7 ms a second is -0.17 %, at every `T`.

So `T` bounds no pitch effect. Put this in place of the current bound, in both languages.

**2. Spikes are not phase.** Draft `:56` groups R0557's t = 100-215 (-0.1 to -1.9 ms) with R0555's t = 300-345 as "a phase against an arbitrary anchor, not an overrun". Several of those windows have **one or two late fields**:

| window | late fields | lead_min |
|---|---|---|
| t = 100 | 1 | -0.2 ms |
| t = 110 | 1 | -1.3 ms |
| t = 115 | 1 | -1.7 ms |
| t = 240 | 2 | -1.6 ms |

Those are isolated single-field overruns, repaid by the next fields.

R0555's t = 300-345 is the other case: 160-200 late fields, each wait resetting the slack to 0 (`main.c:1535`). The phase is arbitrary only against the display and the DAC; each late field did complete after its schedule.

The 3.5 ms floor argues for `T` above the second case only. Say plainly that `T` = 5 ms also forgives real isolated overruns of up to 5 ms. That is the relaxation he is being asked to accept.

**3. His ear's reports belong on the page.** Rule L's ear clause is quoted (`:5`), but the data the repository holds on it is not. R0555: *"CI sono crepitii a t=45; 115 e 130"*; R0557: *"presenta solo i crepitii già rilevati in 555"* (`SIMD_PATHS_MILESTONE_STATE.md:267`). In both captures:

| window | strict `late` | `lead_min` | at `T` = 1 ms | at `T` = 5 ms |
|---|---|---|---|---|
| t = 45 | 250 fields | about -0.4 s | fails | fails |
| t = 115 | 1 field | -1.7 ms | fails | **passes** |
| t = 130 | 0 | +1.3 ms | passes | passes |

So neither count explains the crackles (t = 130 has none late), and the ear clause stays their only judge. Tell him this in Parte 2, because it is the only perceptual datum near the threshold he is asked to choose.

### C4 - CHANGE. If (c') with firmware is kept (his choice, or as a diagnostic), five omissions

**(a) A frozen check fails.** Any unconditional edit of `main.c` breaks `check_smp_barrier.sh` B11. B11 takes `main.c` through the frozen view and requires it to equal R0536's base byte for byte (`check_smp_barrier.sh:944-946`). Only `AM_CORES*` conditionals are resolved (`tests/r0542_frozen_view.py:43`), and R0550's layer "must be RE-CUT in any commit that edits main.c" (`:179-184`).

**Verified by mutation:** one ` late5=` token in the `aw:` block gives `[FAIL] B11: (b) src/hal/rpi4/main.c ... is not the base file`. B12, F3 and `check_smp_release` still pass.

(c') needs a seventh declared layer for `main.c`, on R0550's precedent (`bc50709d`). The draft's "no build predicate" (`:44`) is true, but it is not "nothing to the frozen checks".

**(b) The wrong grammar is named.** `tests/check_cores_log_grammar.sh`'s token table lists the literals of `board_cores.c` (`:84-86`, `:352`), not `main.c`'s `aw:` block.

The checker that matches the status line **whole, in order**, with ` late=\d+` followed by ` kbd_present=`, is R0540's `check_reference_grammar.sh` (`:39-42`, `:60`). R0544's acceptance reader imports it unedited for its R and P arms (`speedup_reading.py:13-16`).

The readers that take `aw:` by regex all anchor on ` aw: fields=` and stop at the digits (R0540 `reference_sitting_rule.py:50`, R0542 `cores_sitting_rule.py:272`, R0544 `speedup_reading_2.sh:32`), so they stay valid.

Use R0546's method (`old_grammars_on_flip.sh:2-9`): the old checkers, unedited, run on a synthetic capture carrying the new tokens. State which recipes still read by R0540's whole-line grammar are built from the edited HAL.

**(c) The tests are in the wrong place.** "R0489's host test gain the tokens" (`:77`) breaks the CLAUDE.md rule that a release's new tests go in its own `tests/`. R0489's spec section 5 also requires that the unit's existing test "pass unchanged". Put the boundary cases (-4,999, -5,000, -5,001; a window with no paced field) in R0558's `tests/host/`.

**(d) "Bytes change, behaviour does not" (`:48`, `:77`) is too strong.**

The UART is not a concern:
- a print is a copy into a 4,096-byte ring (`uart0.c:83-113`);
- the longest *Spooky Town* status line is 1,033 characters, and the tokens add at most about 31;
- R0555 reads `tx_stalls=0`;
- core 0 pays microseconds a window.

The layout is the concern. ADR-0057 D1 measured an image-level variance of **6.3 %** that survives the toolchain-default layout (branch mispredictions). Its row R-LAYOUT-LOTTERY triggers on "any cross-image performance comparison", and every core-0 comparison R0558 makes against R0555 and R0557 is one. Either land the bytes with R0558's speed code, so the layout changes once, or read `brmis`/`cyc` against the previous image.

**(e) Two further gaps.**
- "R0558's reader prints both" (`:78`) names no reader. Name the file and give it a selftest.
- R0555's frozen reader (`k_allp_rule.py`) reads only `[CK]` and `throttled=`, so it is untouched either way. Say so rather than asserting it.

### C5 - CHANGE. The higher documents still carry the false premise

**The Release Document,** which outranks the specs (Manifest 11.1), is not annotated:

- `R0558_Spooky_Core0.md:33`: Q3 "Consiglio (a): costa 5 ms di laten[za]";
- `:56`: "Q3 a: a governor lead of about 5 ms, rule L unchanged";
- `:65`: "The governor lead (his Q3 a)".

Annotate them in the house form ("Fixed, not worked around"). Point to Gate 0 section 14 and to Parte 2 as the question put again.

**In the Italian page:**
- `:6` still says the lead "non basta ... un lead è un cuscinetto ... Da solo ripulisce 16 finestre". That is the physical framing B1 withdrew, and it comes before Parte 2's correction. Rewrite it as a threshold: "a 5 ms threshold, lead or count, reads 0 in 16 of 33 windows".
- `:3` still titles the draft "ADR-0052 Emendamento A3".

### C6 - CHANGE. The architecture class of each option, and the omissions in (a)'s "Needs"

The draft is inconsistent with itself: `:4` says (c') *amends* ADR-0056 A3.5 and R0489's window, while `:79` says A3.5 "gets a note". Recommended classification:

| | (c0) reading only (B1) | (c') with firmware | (a) governor headroom |
|---|---|---|---|
| Genuinely new architecture | no | no: a HAL report-path addition to ADR-0056 A3.5's pure unit, on ADR-0059 D3's line, with R0489's precedent (same unit, same line, no ADR then) | no (review 1, N10): a parameter of ADR-0052 D1 |
| ADR (7.5) | none: no architectural decision; the instrument is unchanged | none; an **annotation** to A3.5, whose decision (report-only, host-checked arithmetic) stands | **ADR-0052 Amendment A3** |
| Spec | none | R0489's `audio_status_window.md` sections 2 (table) and 3 (format), amended where they live with an annotation, or superseded by R0558's own Gate 1 spec citing them | R0558's Gate 1 spec of the headroom |
| Frozen checks | none | the seventh `main.c` layer (C4 a); grammar proof (C4 b) | CD7 EXEMPT (`:69`), **plus CD1's declared CMake layer** (a new option fails CD1's hunk pin, `check_cores_default.sh:5-7`) **and a B11 layer**: `#if AMINDS_GOV_HEADROOM_US` (`:71`) is not an `AM_CORES*` conditional, so the frozen view keeps it. Neither is in `:48` or `:69` |
| His ratification | rule L restated, verbatim, in R-SPEED-SPOOKY (`SIMD_PATHS_MILESTONE_STATE.md:267`), with `T` (B2) | the same | the same, plus ADR-0052 A3 |
| Gate Model | session model (Sonnet) for every Gate | session model; this Opus Gate 2 is more than the class needs | Gate 0 section 10's escalation (Gate 2 on Opus); this review covers that class |
| Manifest | 4.4 untouched in all three: no machine change, the same published state for the same input. 17.7 is not touched: the relaxation is an acceptance reading while `ratio=100` and the ear clause stand, not a change to a real-time requirement | | |

### N7 - NOTE. Exactness of each option

**(c') and (c0) are exact by construction.** They read the same `lead_us` that strict `late` reads, before the wait (`main.c:1517-1520`), with the same truncation toward zero.

**The comparator must be strict.** Use `lead_us < -T`, as the draft has it (`:77`). Then `late_T` equals (a)'s `late'` exactly in the printed integer domain whenever `L` is a whole number of ticks. For example, `L` is 270,000 ticks if `cntfrq_el0`, read at `gov_prime`, `main.c:1257`, is 54 MHz. The proposed boundary cases -4,999, -5,000 and -5,001 are the right ones.

**(a) is equivalent only to within one throttle-loop iteration on the board.** Both loops exit at the first poll at or after their target (`main.c:1522-1538`), and the poll body includes `am_audio_rpi4_drain`. So `d_k = L` holds to that quantum, not exactly.

**Away from steady state (a) is weaker.** After a re-prime under load, `d_k < L`, so (a)'s `late'` counts `lead < -d_k`, which is at least `late_L`. This is one more small point for (c0)/(c').

### N8 - NOTE. The simulation

`lead_equivalence_sim.py:25` adds `if k0 is None: continue`, which is not in review 1's Appendix A. A run in which the shift never establishes is skipped silently, so `mismatches 0` could be vacuous.

I re-ran it with a counter: **`mismatches 0 skipped 0`**. Print the skipped count in the script and in its `.out`.

### N9 - NOTE. Review 1's option (c) is dropped without a reason

Review 1's (c) redefines `late` itself as "more than `L`". It is dominated by (c0) and (c'), because it loses comparability with every capture since R0489. Add it to "Alternatives rejected" with that reason.

### N10 - NOTE. "85 ms"

Alternative 3 (`:89`) and the Release Document (`:34`) give the ring as 85 ms. That is 4,096 pairs at 48 kHz. At the output's 55,441.5 pairs a second (`am_audio_rs_window.h:54-57`), 4,096 pairs (`am_audio_rpi4.h:54-55`) is **73.9 ms**. The argument stands, since 109 ms exceeds either.

## What the re-attempt needs

1. **B1:** (c0) added and, unless argued otherwise, recommended. The identity and the retroactive table go into the draft and Parte 2.
2. **B2:** `T` fixed before the sitting. The offered values must be readable.
3. **C3 and C5:** the corrections to the text, in both languages. His crackle reports go on the page.
4. **C4 and C6:** apply only to the options that write code.

**A re-read by a blind reviewer of Parte 2 and the draft's options section** is enough. If his informed answer is (c0), there is no code and no further Gate 2. If it is (a) or (c'), a PASS WITH CHANGES is the expected outcome at most, conditional on C4 or C6.
