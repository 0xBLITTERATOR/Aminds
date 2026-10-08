# ADR-0072 Amendment A2 — blind Gate 2, attempt 5

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (recorded rule-14 deviation, as attempts 1–4), blind, on 2026-10-08 against revision 5 at `fb486be2`. Recorded verbatim below (the reviewer has no Write tool).

---

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This is a recorded rule-14 deviation from the Sonnet default, as in attempts 1–4. I could not observe the effort setting. The review was blind: no edits, no commits, and no files created in the repository (my scripts lived in the session scratchpad). I ran Python only with `-I -B`, and `git status` is clean.

**Disclosure.** At the end of the review `git log` showed one commit after `fb486be2`: `b841fa18`. It changes only `docs/adr_history.md`, and records Francesco's answer to Q5: *"My choise is (a) keep 1/3 knowingly"*, with A2 still not ratified. My findings are about revision 5 as written, which states rule (b). Where his choice changes what revision 6 must do, I say so (C0).

# R0532: blind Gate 2 of ADR-0072 Amendment A2, attempt 5 (revision 5 at `fb486be2`)

## Verdict: **PASS WITH CONDITIONS** (a recommendation for Francesco, not a gate-pass)

- **R4-B1 is closed.** Nothing in the text calls the `r` price a bound any more. 1/3 cycle is stated as a declared price, below the control's average cost of about 0.5. Q5 states both directions with their sizes, and offers (a) honestly.
- Rule (b) is applied the same way in the price list, P3, both hypotheticals, the slip-through paragraph, the decision table, the Register and Q5. Every number reproduces.
- **There are no BLOCKING findings.** I found three new defects. None lets the sitting pass a release it should not, and none changes a ratified text. Each is a condition:
  - V's steady-state "`ratio` ≤ 99" clause can void K at K's own predicted centre.
  - An inside-band gain carried by fewer mispredicts can close R-PRES-COPY.
  - An adverse `r⁺` can hide a copy shortfall that the mispredicts then "attribute". Q5's new sentence "conservative on both sides" overstates the rule because of this.
- With Francesco's choice of (a), revision 6 must rewrite the rule as (a) everywhere it now states (b) (C0).

## What I verified myself

| claim | how | result |
|---|---|---|
| only documents changed | `git diff --stat bf86fac2 fb486be2 -- src include tests tools CMakeLists.txt reference docs/adr …/window_copy.md …/R0532_Window_Copy.md` (and the same from `445d0968`) | empty ✓. The diff touches 3 files: A2, spec r3, the attempt-4 record |
| hunks stay inside the declared scope | `git diff -U0` hunk headers | spec: titles, the rev-5 table, §2 item 6, §6 only. A2: titles, the table, Context 4 (:112), *How a failure is read* (:157), Register (:202, :205), Q5/Q6 (:220-224), Verification, Citations ✓ |
| no bound language about `r` left | scripted search of both files for "lower bound", "cannot have cost less", "is not used", "at least" | only history rows and properly framed sentences remain ✓. The "sixth place" is real: rev-4 spec `:173`, "costs or saves at least" (see m2) |
| worked values | recomputed | `F` 250.402; `dI_s` 1.68507 × 10⁹; `g_f` 4.4634; `g_c` 6.9004; band 3.9634–7.4004; τ in cycles 6.667 × 10⁷ ✓ |
| Hypothetical 1 (X = 6.968 × 10⁸) under rule (b) | each row | +80/0 attributed; +50/0 undetermined; +30/0 not attributed; −10/0 adverse; +80/−0.6 → 8.0 / 18.0 attributed; +50/−0.6 → 5.0 / 12.0 undetermined; +30/−0.6 → 3.0 / 8.0 "carried by `r`"; 0/−0.6 → 0 / 2.0 not attributed; −0.9 marked P1 fails. All ✓ |
| Hypothetical 2 (Z = 2.289 × 10⁸) under rule (b) | each row | −30 flagged; −20 undetermined; −10 not flagged; +5 adverse; −15/+0.3 → 2.5 / 4.5 flagged; −10/+0.3 → 2.0 / 3.5 undetermined; 0/+0.3 → 1.0 / 1.5 not flagged, `r` named, row open; 0/+0.5 → 1.67 / 2.5 undetermined. All ✓ |
| the slip-throughs | recomputed | Attempt 3's case (`g` = 2.5): X 2.391 × 10⁸ against E_s(20) 2.000 × 10⁸, not attributed. It becomes undetermined from M ≥ 1.96 × 10⁶; rev 4 attributed from M ≥ 3.91 × 10⁶. Attempt 4's case (`g` = 2.6): Y_K 9.66495 × 10⁹, X 2.266 × 10⁸, E_s(20) 2.333 × 10⁸, undetermined (carried by `r`). Under (a) its range is 2.5466 to 3.963 (1.917 points), 1.792 points at the control's price, 0.324 cycle needed per instruction. The `g` = +1.5 probe needs r ≤ −1.097 × 10⁹, which P1 refuses. All ✓ |
| C1 example | `g` 4.0, `r` +0.6 × 10⁹ | Y_K 9.4937 × 10⁹, then 9.6937 × 10⁹, `g′` 2.370 ✓ |
| C3 deficits | script over `logs/r0532_A1.log` | 0.051 s at `t` = 5; 11.578 s [11.15, 12.01] at `t` = 60; 30.046 s [29.11, 31.00] at `t` = 120. Steady-state ratios 78 77 77 76 75 74 90 74 74 75 75 75. All ✓ |
| `ratio` rounding | `src/hal/rpi4/guest.c:1094-1099` | rounded to nearest (`+ den/2`), as V says ✓ |
| deficit cross-check (new) | `lead_min_us` on the same lines: the governor's field lead (`main.c:1348-1351`, `am_audio_rs_window.c:125-126`, printed at `main.c:2041-2049`) | follows the reconstructed deficit within 0.28 s at every `t` (`t` = 60: −11.803 against 11.578) ✓ |
| m-a | `logs/r0528_P1.log` after `:180` | `bplcon0` reads 2200, 3200, 1200, C200, 5200, 0200, 6200, 4200, all with bit 2 clear. `$1302`, `$A302`, `$0302` appear only at `:68-179` ✓ |
| m-b | `tools/board_compare.sh:21` (DAMAGE), `:36-41` (verdicts; `:41` "exit 1 if that comparison FAILs") | ✓. A2 `:157` matches spec Part 3 |
| m-c | `src/hal/rpi4/main.c:3568` | the `_Static_assert(…FIRST_LINE + …LINES <= 313u, "the window must fit the field")` ✓ |
| m-d citations | `am_bus.c:1418` (clamp to 912), `:1419`, `:1428-1439` (window and `memcpy`; 898 = 258 + 640); `am_denise.c:2173` (`rows_produced++`); `am_denise.h:113` | ✓ |
| m-e | spec P1 | "re-centred", 0.985–2.385 ✓ |
| R0460 citations used by the price bullet | `a72_trm_r0p3_fetch_unit.txt:10`; `gate4_sitting_result.md:16`, `:52-55`, `:60-63` | ✓ |

## What is genuinely new; ADR count

Nothing architectural is new in revision 5. Only the pass rule's text and the V clause change. The count stands: **no new ADR number; ADR-0072 A2 plus in-place annotation of ADR-0057 D2.2 and D6.0.** The boundary analysis (§14.3, §14.4, §16.3, §6.3) is as attempt 4 found it.

## R4-B1: verified closed

- **Bound language removed.** Spec `:179` (serial-phase paragraph), `:184` (price bullet), `:194` (P1), A2 Context 4 (`:112`), R-LAYOUT-LOTTERY (`:205`) and Q5 (`:220-222`) now all say "declared price … not a bound". The reason given is the right one: the fetch ceiling bounds a window's total, not a marginal instruction.
- **Q5 states both directions with sizes:**
  - Shortfall side: over-excuse of up to 2.33 × 10⁸ cycles, about 1.8 points, at P1's edge. As a `g` that is 2.55 to 3.96, up to 1.92 points below the copy's own floor.
  - Surplus side: under-flagging when an `r` instruction costs more than 1/3.
- **Option (a) is offered honestly.** Q5 says the attempt-4 case would be attributed and K would freeze, and that this is the trade for fewer returns to Gate 3. "Orchestrator's decision, not Francesco's ratification" is labelled as such (A2 `:11`, spec `:9`).
- **My own re-attempt through `r⁻`, under (b):** I could not get a shortfall attributed through `r⁻`. The residual sits only in E_s(20), so the best it reaches is "undetermined", which goes to Gate 3 unless Francesco rules. Two other slip-throughs do exist; they are C2 and C3.

## BLOCKING

None.

## Conditions

### C0: write option (a), Francesco's recorded choice, into the rule consistently (revision 6)

Revision 5 states rule (b) throughout. Under (a) the bills become:
- shortfall: E_s(10) = 10·M⁺ + r⁻/3 and E_s(20) = 20·M⁺ + r⁻/3;
- surplus: E_u(10) = 10·M⁻ + r⁺/3 and E_u(20) = 20·M⁻ + r⁺/3.

These places must change together: spec `:184` (the "Rule (b)" sentence), `:187-189`, `:197-198` (the "carried by `r`" label goes; with `r` in E_s(10) an `r`-carried excuse can be attributed), `:201`, `:209-212`, `:224-227`, `:231-233`, the decision table `:242-243`, A2 Context 4 (`:112`), R-LAYOUT-LOTTERY (`:205`) and Q5 (`:222`).

Recomputed rows for checking revision 6:

**Hypothetical 1**
| M (×10⁶) / r (×10⁹) | E_s(10) / E_s(20) (×10⁸ cycles) | outcome |
|---|---|---|
| +80 / −0.6 | 10.0 / 18.0 | attributed |
| +50 / −0.6 | 7.0 / 12.0 | **attributed** |
| +30 / −0.6 | 5.0 / 8.0 | undetermined |
| 0 / −0.6 | 2.0 / 2.0 | not attributed |

**Hypothetical 2**
| M (×10⁶) / r (×10⁹) | E_u(10) / E_u(20) (×10⁸ cycles) | outcome |
|---|---|---|
| −15 / +0.3 | 2.5 / 4.0 | flagged |
| −10 / +0.3 | 2.0 / 3.0 | undetermined |
| 0 / +0.3 | 1.0 / 1.0 | not flagged, `r` named, row stays open |
| 0 / +0.5 | 1.67 / 1.67 | **not flagged** (was undetermined), `r` named, row stays open |

**Slip-throughs**
- Attempt 3's (`g` = 2.5, M = 0): E 2.0 × 10⁸ against X 2.391 × 10⁸. Still not attributed, so still caught. It is attributed from M ≥ 3.91 × 10⁶.
- Attempt 4's (`g` = 2.6): attributed. This is the exposure Francesco accepted.

Q5's paragraph recommending (b) and saying "conservative on both sides" must go or be rewritten (see C3).

### C1: V's steady-state "`ratio` ≤ 99" clause voids K at its own predicted centre, and the reason it gives is false

- **The text** (spec `:193`): "a 100 or more there would mean the machine caught up with real time."
  - That is false. Catching up means the cumulative deficit reaches zero.
  - With 11.6 s of deficit at `t` = 60, one window at 100 or 101 removes at most about 0.05 s of it.
- **The window it trips on.** The steady-state window `t` = 95 is light: 90 in `r0532_A1.log:101` and `r0528_P2.log:101`, 89 in `r0528_P1.log:212`.
  - The per-window saving is a fixed number of cycles, so the gain in points is larger in a light window.
  - K's predicted `ratio` there [inferred: `R_C·Y_C/(Y_C − S)`, with `Y_C` = 7.5 × 10⁹ × 100/`R_C`]:

    | C's `ratio` in that window | K at the floor | K at the centre (IPC 2.0) | K at IPC 1.9 |
    |---|---|---|---|
    | 88 | 94.2 | 97.7 | 98.2 |
    | 89 | 95.4 | 98.9 | 99.5 |
    | 90 | 96.5 | 100.1 | 100.7 |

  - A working remedy therefore plausibly prints 100 there. V voids Part 2, and two voids stop the sitting.
- **The safe direction.** It does not pass a bad release. It wastes the sitting, and it puts a false statement in front of Francesco.
- **Fix:** replace the clause with what the governor's logic actually needs:
  - the part's deficit, computed from the ratios as V already defines it, stays at least 1 s at **every** steady-state status line;
  - optionally, `lead_min_us`, the governor's own field lead, which is unrounded and matched within 0.28 s here, is recorded as a corroborating reading;
  - drop "`ratio` ≤ 99" and its sentence.

  K's own deficit at `t` = 60 is about 5 s at the centre prediction [inferred], so the 1-s threshold holds.

### C2: an inside-band gain carried by fewer mispredicts closes R-PRES-COPY

- **The gap.** Inside [g_f − τ, g_c + τ], P2 and the decision table never look at M. Only `r` is "named" (C1 of attempt 4). R-PRES-COPY's closing text needs "as predicted, no layout-assisted flag", and no flag is computed inside the band.
- **Slip-through** [inferred]:
  - The copy saves only 4.0 × 10⁸ cycles: 3.13 points alone, a 1.6 × 10⁸-cycle shortfall below the floor, which would go to Gate 3 with M = 0.
  - Mispredicts are M = −12 × 10⁶, half of R0460's scaled flip of 24 × 10⁶ a window: 1.2 × 10⁸ cycles at 10.
  - Result: `g` = 4.114, **inside**. "The time is as predicted", R-PRES-COPY may close with Part R.
  - Part R's K-against-R mispredict flag does not catch it, because K's gain over R is dominated by the copy.
  - With the copy at 3.0 × 10⁸ cycles it needs M = −22 × 10⁶.
- **Also false as a result:** spec `:195`'s "the gain is no smaller than the physical floor of the copy's own removal (within noise)".
- **Fix (Francesco's choice of form):**
  - either a named M⁻ inside the band (10·M⁻ > τ in cycles, i.e. M < −6.7 × 10⁶) keeps R-PRES-COPY open, mirroring attempt 4's C1;
  - or the one test that covers both C1 and this case: close only if Y_K + E_u(20) ≤ Y_C − dI_s/3 + τ in cycles, meaning the copy alone, after the favourable layout terms are removed at their high price, still reaches the floor less τ.

  A not-flagged surplus passes that test automatically (Z > E_u(20)). The C1 example and the case above fail it, as they should.

### C3: an adverse `r⁺` can hide a copy shortfall that the mispredicts then "attribute"; Q5 overstates the rule

- **The gap.** On the shortfall side an adverse `r⁺` (K retired fewer non-copy instructions) "counts zero — it is not netted" (spec `:191`). Attribution compares 10·M⁺ with X. But X already contains the time `r⁺` saved, so it understates the copy's own shortfall.
- **Slip-through** [inferred]:
  - The copy saves dI_s/3 − 2.0 × 10⁸: 2.81 points alone, 1.65 below the floor.
  - `r` = +0.6 × 10⁹ saves 2.0 × 10⁸ at the declared price.
  - M = +25 × 10⁶ costs 2.5 × 10⁸.
  - Result: `g` = 2.413, X = 2.50 × 10⁸, E_s(10) = 2.50 × 10⁸, so **attributed**: K is not returned to Gate 3 and freezes.
  - Without the `r⁺`, the same copy gives X = 4.5 × 10⁸, which is undetermined and goes to Gate 3.
  - The size of the exposure is up to `r⁺`/3, 2.33 × 10⁸ cycles at P1's edge. That is the same size as the exposure Francesco accepted under (a), but in a direction Q5 does not name.
- **Not new, but not covered either.** The no-netting rule predates revision 5. The spec's bracket says "the record says so and Francesco decides", yet the decision table's attributed row says K freezes without a ruling (`:242`). That is an internal contradiction.
- **New in revision 5:** Q5 `:222` says the rule is "conservative on both sides of the copy's question", which this case falsifies.
- **Fix:** either
  - net an adverse `r⁺` into the shortfall at the declared price (attribute iff E_s(10) ≥ X + r⁺/3). Under (a) this is the consistent form: if `r⁻` excuses at 1/3, `r⁺` should count against at 1/3; or
  - route an attributed shortfall with a named `r⁺` to Francesco's ruling in the decision table, and state this exposure in Q5 with its size.

  Either way, remove "conservative on both sides". It is moot under (a) anyway.

## Minor notes

- **m1.** Spec `:179` (and rev-5 table `:13`) says the serial-phase assumption "would be false" for `r`. Nothing in the record shows that. Say "is not supported, and may be false" (§6.4).
- **m2.** The revision table claims a "sixth place". Revision 4 also had "cycles at least" in two hypothetical rows (rev-4 spec `:188`, `:200`). Both are rewritten, so only the count in the table is off.
- **m3.** A2 Context 4 (`:112`, "at least `dI_s` ÷ 3") and Consequences (`:193`, "at least +4.46 points") state the copy's floor without the serial-phase qualifier that spec `:179` and Q5 carry. It errs in the safe direction, and attempt 4 accepted it. Add the qualifier, in line with what R4-B1 removed for `r`.
- **m4.** Hypothetical 2 row −15/+0.3: `r` is also named (1.0 × 10⁸ > 6.67 × 10⁷). The outcome does not change, since it is flagged and open anyway.

## Status of attempt 4's items

| item | status |
|---|---|
| R4-B1 | ✓ closed in every place, plus the sixth (and the two rows in m2). Both directions are in Q5, (a) is offered, rule (b) is applied consistently. Superseded for revision 6 by Francesco's (a): C0 |
| C1 | ✓ Closing `:251`, P2 `:195`, decision table, Register `:202`. Extended by my C2 to M⁻ |
| C2 | ✓ every `r` row is within ±0.7 × 10⁹; the −0.9 row is marked "P1 fails" |
| C3 | ✓ applied as asked, and the numbers reproduce. The remaining steady-state clause still voids falsely: my C1 |
| m-a to m-e | ✓ all |

## Files

- **Reviewed:**
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_0072_a2.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy_r3.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/gate2_blind_review_a2_4.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_history.md` (at `b841fa18`)
- **Evidence:**
  - `/home/francesco/projects/Aminds/logs/r0532_A1.log`, `/home/francesco/projects/Aminds/logs/r0528_P1.log`, `/home/francesco/projects/Aminds/logs/r0528_P2.log`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/gate4_board_sitting_partA.md`
  - `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/am_audio_rs_window.c`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_denise.c`, `/home/francesco/projects/Aminds/include/aminds/am_denise.h`, `/home/francesco/projects/Aminds/tools/board_compare.sh`
  - `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/docs/sources/a72_trm_r0p3_fetch_unit.txt`, `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/docs/gate4_sitting_result.md`

Final approval of A2, and whether C0–C3 are applied before the run sheet is written, rest with Francesco.
