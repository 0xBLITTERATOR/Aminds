# ADR-0072 Amendment A2 — blind Gate 2, attempt 6

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (recorded rule-14 deviation, as attempts 1–5), blind, on 2026-10-08 against revision 6 at `7993b6b9`. Recorded verbatim below (the reviewer has no Write tool).

---

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This is a recorded rule-14 deviation from the Sonnet default, as in attempts 1–5. I could not observe the effort setting. The review was blind: no edits, no commits, and no files created in the repository (my scripts lived in the session scratchpad). I ran Python only with `-I -B`, and `git status` is clean.

# R0532: blind Gate 2 of ADR-0072 Amendment A2, attempt 6 (revision 6 at `7993b6b9`)

## Verdict: **PASS WITH CONDITIONS** (a recommendation for Francesco, not a gate-pass)

- **C0–C3 and m1–m4 are applied as asked.** Every number reproduces.
- **There are no BLOCKING findings.**
- **The open limitation (an adverse mispredict count, M < 0, inside a shortfall) must be netted.** It should not be left as a disclosed limitation.
  - C3's reasoning applies to it word for word.
  - The rule does not bound M the way P1 bounds `r`.
  - The disclosed size is too small by up to a factor of 2.
  - Combined with the exposure Francesco accepted, it lets a copy that saved nothing be "attributed".
- **New slip-through (not named in the record).** C3's netting only runs when `g` is below the band. When favourable layout terms (`r⁺` or `M⁻`) lift `g` into the band, K freezes as "the remedy works as to time", even if the copy delivered half its floor or nothing. R-PRES-COPY stays protected (the closing test catches every case I built), so the consequence is the same kind attempt 5 graded as conditions. Hence a condition, not BLOCKING. **R6-C1 should be applied before ratification, not after it.**
- **`a2_questions_it.md` is broadly faithful.** It says A2 is not ratified, and it quotes Francesco's decision accurately. It does carry one recommendation and one fact that A2 does not carry, and it leaves out three things that matter for ratification (R6-C3).

## What I verified myself

| claim | how | result |
|---|---|---|
| only documents changed | `git diff --stat fb486be2 7993b6b9 -- src include tests tools CMakeLists.txt reference docs/adr …/window_copy.md …/R0532_Window_Copy.md` | empty ✓. Five files changed: A2, spec r3, `adr_history.md`, the attempt-5 record, the Italian file |
| worked values | script | `F` 250.402; `dI_s` 1.68507 × 10⁹; `g_f` 4.4634; `g_c` 6.9004; band 3.9634–7.4004; τ in cycles 6.667 × 10⁷; closing right side 9.50498 × 10⁹ ✓ |
| Hypothetical 1 under (a) + C3 (`X` = 6.968 × 10⁸) | every row | +80/0 attributed; +50/0 undetermined; +30/0 not attributed; −10/0 not attributed; +80/−0.6 10.0/18.0 attributed; +50/−0.6 7.0/12.0 attributed; +30/−0.6 5.0/8.0 undetermined; 0/−0.6 2.0/2.0 not attributed; +80/+0.3 `X*` 7.968 attributed; +80/+0.6 `X*` 8.968 undetermined. All ✓ |
| Hypothetical 2 (`Z` = 2.289 × 10⁸; allowance 5.764 × 10⁸) | every row and closing margin | −30/0 flagged, −0.24; −20/0 undetermined, +1.76; −10/0 not flagged, +3.76; +5/0 not flagged, +5.76; −15/+0.3 flagged, +1.76; −10/+0.3 undetermined, +2.76; 0/+0.3 not flagged, +4.76; 0/+0.5 not flagged, +4.10; −15/−0.3 `Z*` 3.289 not flagged, +2.76; −20/−0.3 undetermined, +1.76. All ✓ |
| slip-throughs of attempts 3–5 | recomputed | **A3:** `Y_K` 9.6774 × 10⁹, `X` 2.391 × 10⁸ against 2.000 × 10⁸, not attributed; undetermined from M 1.96 × 10⁶, attributed from 3.91 × 10⁶ ✓. **A4:** `Y_K` 9.66495 × 10⁹, `X` 2.266 × 10⁸ ≤ 2.333 × 10⁸, attributed; 0.324 cycle an instruction; `g` excused from 2.546 to 3.963 ✓. **A5 C3:** `g` 2.413, `X*` 4.50, `E_s` 2.50/5.00, undetermined ✓. **A5 C2:** `g` 4.114, closing test fails by 2.15 × 10⁸ ✓. **A4 C1:** 9.694 × 10⁹ fails, `g′` 2.370 ✓ |
| the "not-flagged surplus passes the closing test" proof | algebra | it needs `r⁻`/3 ≤ `dI_s`(1/`IPC_C` − 1/3) + τ in cycles = 3.475 × 10⁸ at IPC 2.0; it holds for `IPC_C` ≤ 2.314 ✓ |
| V (C1) | script over `logs/r0532_A1.log` and `logs/r0528_P2.log` | Deficit: 0.051 s at `t` = 5, 11.578 at 60, 30.046 at 120 ✓. K at `t` = 60: 7.08 s at the floor and 4.84 at the centre; 16.57 s at `t` = 120 (centre); the minimum over `t` = 60–120 is at 60 in every case ✓. `t` = 95 window: 96.5 (floor), 100.1 (centre) ✓. `lead_min_us` is within 0.23 s of the deficit from `t` = 60 ✓ |
| V citations | read | `main.c:1220-1228` (absolute deadline), `:1340-1351` (`lead_ticks` = deadline − now), `:1353-1365` (the wait loop), `:2041-2049` (the print); `am_audio_rs_window.c:125-126` (window minimum, plus `late++` at `:128`); `guest.c:1094-1099` (rounds to nearest) ✓ |
| C0 sweep | grep for "rule (b)", "carried by `r`", "conservative on both", "1/`IPC_C` in the 20" | only history tables and A2's revision-5 Verification row (labelled history) remain ✓ |
| m1–m4 | read | spec `:194` "is not supported … and may be false" ✓; revision-5 table clause ✓; A2 Context 4 (`:127`) and Consequences (`:208`) carry the serial-phase qualifier ✓; H2 row −15/+0.3 "`r` also named" ✓ |

## What is genuinely new; ADR count

Nothing architectural. Revision 6 changes only the pass rule's text, V, and the Italian aid. The count stands: **no new ADR number; ADR-0072 A2 plus in-place annotation of ADR-0057 D2.2 and D6.0.** The boundary analysis (§14.3, §14.4, §16.3, §6.3) is as attempts 4 and 5 found it.

## The disclosed limitation (M < 0 inside a shortfall): it must be netted

Here is why "disclosed and put to Francesco" is not enough.

1. **C3's reasoning applies verbatim.** X already contains the time that fewer mispredicts saved K, so X understates the copy's own shortfall. Revision 6 nets `r⁺` for exactly this reason and leaves `M⁻` out. The `M` price (R0460's 10–20) is in fact better sourced than `r`'s declared 1/3.

2. **The disclosed size is wrong.** The hidden amount is the true saving of the missing mispredicts, 10 to 20 cycles each, so up to **20·|M|**.
   - Spec `:206` itself says "10 to 20 cycles for each mispredict" and then "up to 10·|`M`|".
   - A2 Q5 (3) says "up to 10 cycles × |`M`|".
   - The Italian file says "al massimo 10 cicli per salto".

3. **It has no bound in the rule.** P1 bounds `r`; nothing bounds M. At R0460's scaled flip (about 24 × 10⁶ a window), the hidden shortfall is 2.4 to 4.8 × 10⁸ cycles: 1.8 to 3.6 points at the control's price per point. That is larger than the accepted `r` exposure of 1.79.

4. **Worked [inferred], with `r` honestly priced at exactly 1/3:**
   - The copy saves 1.0 × 10⁸ cycles (18 % of its 5.617 × 10⁸ floor).
   - M = −24 × 10⁶ at 20 cycles.
   - `r` = −0.7 × 10⁹.
   - Result: `g` = 2.693, `X` = `X*` = 2.15 × 10⁸, `E_s(10)` = 2.333 × 10⁸, so **attributed**. K freezes with no ruling (decision table `:263`).
   - At 10 cycles a mispredict, the copy still passes from about 3.4 × 10⁸ cycles (61 % of the floor).

5. **It compounds with the accepted exposure.** Take a copy that saved nothing, `r⁻` = 0.7 × 10⁹ costing nothing, and M = −24 × 10⁶ at 20 cycles. Then `g` = 3.782, `X` = 0.82 × 10⁸ ≤ 2.333 × 10⁸, so **attributed**.

6. **The reason given for leaving it, "because the review did not ask" (A2 Q5), is not a reason on the merits.**

7. **Netting costs little.** It can only cause a false return to Gate 3 when a favourable flip coincides with a copy near the floor. The undetermined tier and Francesco's ruling already absorb that case.

If Francesco nonetheless wants it kept, Q5 must state points 2 to 5 and R6-C1(b) below, and he must accept it in so many words, as he did (a). My recommendation is to net it.

## New slip-through: the band bypasses C3's netting

P2 tests the raw `g`. Inside the band the decision table says "the remedy works as to time; K may freeze" (`:262`). The favourable terms that C3 nets in a shortfall (`r⁺`), and the `M⁻` that is never netted, are never given back there.

| copy saves (`dI_s`/6 = half the floor) | `r` | `g` | branch | `X*` (copy's own gap) | outcome |
|---|---|---|---|---|---|
| 2.808 × 10⁸ | +0.60 × 10⁹ | 3.789 | shortfall | 2.808 × 10⁸, bill 0 | not attributed → **Gate 3** |
| 2.808 × 10⁸ | +0.67 × 10⁹ | 3.982 | **inside** | 2.808 × 10⁸ (not computed) | **K freezes, "the remedy works as to time"**; closing test fails by 2.14 × 10⁸, so R-PRES-COPY stays open |

- **Same copy, same netted gap, opposite outcomes.** The more favourable layout term turns a Gate-3 return into "works".
- **The same happens with M alone.** Attempt 5's own C3 case with M = 0 instead of +25 × 10⁶ lands at `g` = 4.463, inside, and K freezes. Revision 6 sends the version where K is strictly worse to Gate 3.
- **Even a copy that saved nothing gets in.** M = −25.1 × 10⁶ at 20 cycles (or −50 × 10⁶ at 10) is enough to lift it into the band.
- **A sentence becomes false.** For the same reason the record's sentence "an overlap … lands in a priced shortfall or in Gate 3, never in an excuse" is false (spec `:194`, A2 Context 4 `:127`, Q5 `:235`).
- **Why it is not BLOCKING:**
  - R-PRES-COPY's closing test catches every case above, so the release's original question cannot be falsely answered.
  - The consequence (K freezes, R-PRES-COPY open, numbers recorded) is the kind Francesco accepted with (a), and the kind attempt 5 graded as conditions (its C2 and C3).
  - The fix is text only.

## BLOCKING

None.

## Conditions

### R6-C1: one copy-alone gap, used in every branch (nets `M⁻` and closes the band bypass)

Define G(k) = `Y_K` + k·`M⁻` + `r⁺`/3 − (`Y_C` − `dI_s`/3), with the steady-state means. This is the copy's own gap: favourable terms given back, mispredicts at k cycles.

- **Shortfall (replaces "g < g_f − τ").** The outcome is a shortfall when G(10) > τ in cycles. Then:
  - **attributed** iff `E_s(10)` ≥ G(20);
  - **undetermined** iff `E_s(10)` < G(20) and `E_s(20)` ≥ G(10);
  - otherwise **not attributed**.

  Since `M⁻` > 0 forces `M⁺` = 0, with M < 0 this reduces to `r⁻`/3 against G. Each comparison uses the low end of the bill and the high end of the add-back, mirroring the tiers' own logic.
- **Inside / not-flagged surplus.** When G(10) ≤ τ in cycles, "the remedy works as to time; K may freeze" stands. **The closing test is exactly G(20) ≤ τ in cycles**, so it becomes the 20-tier of the same quantity. Between the two thresholds, K may freeze and R-PRES-COPY stays open, as now.
- **A working copy is not falsely failed.** A copy at or above its floor, with true costs at or above the prices, has G(10) ≤ 0.
- **Recompute** the two hypotheticals' M < 0 rows, the A5-C3 M = 0 variant, and the half-floor example above.
- **Francesco may prefer a single price** (10) for the add-back. Then the residual exposure (10·|M| per mispredict above 10) must be stated in Q5.

### R6-C2: text corrections to the rule and to Q5

- **(a)** Make "never toward an excuse" true or qualify it (spec `:194`, A2 Context 4, Q5). After R6-C1 it holds up to the declared prices, so say "at the declared prices".
- **(b)** Correct Q5 (2), "R-PRES-COPY is protected from the first by the closing test", and spec `:199`.
  - **The problem.** The closing test gives `r⁺` back at the same 1/3, so it protects R-PRES-COPY only up to that price. A residual of (cost − 1/3)·`r⁺` remains.
  - **Example [inferred].**
    - The copy alone is worth 3.17 points, below the band's lower edge.
    - `r⁺` = 0.6 × 10⁹ at a true 0.5 cycle each.
    - `g` = 5.69, inside the band.
    - The closing test passes by 1.0 × 10⁷, so **R-PRES-COPY closes**.
  - **Why only text needs to change.** This is within the surplus-side direction that revision 5's Q5 named and Francesco accepted. The sentence, however, tells him he is protected.
  - **Fix.** State the residual, or price `r⁺` in the closing test at 1/`IPC_C`, the high side, as mispredicts are priced at 20. That is Francesco's choice.
- **(c)** Fix the limitation's size (20·|M|, not 10·|M|) in spec `:206`, Q5 (3) and the Italian file. This is moot once R6-C1 is applied.
- **(d)** Spec `:206`'s bracket ("the record prints it, Francesco decides") contradicts the decision table's attributed row ("no ruling needed"). This is the contradiction attempt 5's C3 found, recreated for M. It is moot once R6-C1 is applied.
- **(e)** Disclose the relaxation of attempt 4's C1 in the Register (R-PRES-COPY) and in Q5.
  - Francesco's decision record lists "R-PRES-COPY stays open … whenever `r` > 0 is named (C1 of attempt 4)" among what "still holds under (a)" (`docs/adr_history.md`).
  - Revision 6 relaxes it. The relaxation is sound (`g` = 9, `r` = +0.3 × 10⁹: margin 4.76 × 10⁸).
  - Only spec Closing (`:274`) states the difference. The Register says only "subsumes", and Q5 and the Italian file are silent.

### R6-C3: `a2_questions_it.md` must match A2 and not go beyond it

- **(a)** Remove "Una risposta 'come raccomandato' per tutte va benissimo" (`:5`). It is a recommendation A2 does not carry, and it invites bundled assent.
- **(b)** Q2 (`:13-15`) does not say what changes in ADR-0057. A2 Q2 states it plainly:
  - D2.2: a poll at every line boundary of the Kickstart step loop;
  - D6.0: a `pmu:` field on every Kickstart status line of every Kickstart image.

  Attempt 1's B2 was exactly an unnamed ADR-0057 amendment, and the Italian file's ready-made sentence ratifies Q2.
- **(c)** Q5 (`:32-33`) needs four changes:
  - add direction (2) and its partial protection (R6-C2(b));
  - correct the limitation's size (R6-C2(c)) and say its consequence (K freezes without Gate 3), or replace the sentence with the netting once R6-C1 is in;
  - mention the C1 relaxation (R6-C2(e));
  - the interval is described only by its lower end ("il minimo fisico … più la tolleranza"); the upper end comes from the control's IPC.
- **(d)** Q7 (`:40`): "omessa per distrazione" is not A2's fact. A2 says the sheet the orchestrator wrote dropped the part "by omission, not by decision". Say that; as written, it is unclear whose omission it was.
- **(e)** The ready-made ratification sentence (`:46`) ratifies "revisione 6" and in the same breath says "Q6 sì (revisione cieca …)". The blind review Q6 asks for is this one. After R6-C1 and R6-C2, the sentence must name the revision that applies them, and Q6 must be restated.
- **What is faithful:**
  - Q1, Q2b, Q3 and Q4.
  - The status line ("PROPOSTO, non ratificato").
  - The quoted decision on Q5 and the accepted exposure's 1.8 points.
  - There is no overstated ratification.

## Minor notes

- **m1.** K's predicted deficit at the interval's edges: I get 7.56 s (lower edge) and 4.39 s (upper edge), and 100.9 for the upper edge in the `t` = 95 window. I took the edges as S at `g` = 3.963 and 7.400 on a ratio-75 window. The record says 7.62, 4.30 and 101.0. The edge definition differs, the difference does not matter, and the record should state which S it used.
- **m2.** `late` = `aw: fields` is a stronger corroboration that the governor never waits. It says every field's lead was negative (`am_audio_rs_window.c:128`). `lead_min_us` is a window minimum: necessary but not sufficient. In both logs, `late` equals `fields` (250 or 251) on every steady-state line. V already reads `late`.
- **m3.** τ in cycles (τ·`Y_C`/`R_C` = 6.67 × 10⁷) uses the control's cycles per point. Near the floor, 0.5 point is about 5.9 × 10⁷ cycles. The rule is lenient by about 7 × 10⁶ cycles; negligible, but worth saying.
- **m4.** V voids a K whose gain is above about 11 points: K's deficit at `t` = 60 falls below 1 s at S ≈ 1.27 × 10⁹. That is correct (the governor would then wait), but the record does not say it.
- **m5.** K's predicted `t` = 5 window is 106 to 112, so the governor waits there. K's real deficit at `t` = 60 is therefore about 0.5 s *higher* than predicted, because the negative early term is clipped. This errs in the conservative direction; state it.
- **m6.** Part 4 is "+3 minutes" in the spec (`:177`) and "four extra minutes" in A2 Q6 and the Italian Q6.

## Status of attempt 5's items

| item | status |
|---|---|
| C0 | ✓ (a) is written into the rule everywhere (b) stood; all rows match attempt 5's tables; "carried by `r`" is gone; (b) is kept as the recorded alternative |
| C1 | ✓ the deficit test replaces `ratio` ≤ 99, the false reason is withdrawn, `lead_min_us` is cited, K's deficit is shown (m1, m2, m4, m5) |
| C2 | ✓ closing test right, attempt 5's case fails, the proof holds; *refined:* R6-C1 (it becomes G(20)), R6-C2(b), R6-C2(e) |
| C3 | ✓ `X*` and `Z*` are right, the attempt-5 case is undetermined, the table's contradiction is fixed for `r`; *extended:* `M⁻` (R6-C1), recreated contradiction (R6-C2(d)) |
| m1–m4 | ✓ all |

Final approval of A2, and whether R6-C1 to R6-C3 are applied before the run sheet is written, rest with Francesco. In my view R6-C1 must be applied, or accepted by Francesco in so many words, before Q5 is ratified.

## Files

- **Reviewed:** `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_0072_a2.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy_r3.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/a2_questions_it.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_history.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/gate2_blind_review_a2_5.md`
- **Evidence:** `/home/francesco/projects/Aminds/logs/r0532_A1.log`, `/home/francesco/projects/Aminds/logs/r0528_P2.log`, `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/am_audio_rs_window.c`
