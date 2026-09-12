# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A3, attempt 2 (blind)

**Model and effort, as configured (§7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default. This is not the Machine Timing design phase (closed 2026-08-24), so
no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json`: a `permissions` block only, with
  no model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  with no `effortLevel` key.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope.** "Amendment A3 (R0454, PROPOSED 2026-09-11, revision 2)",
`docs/adr/0056-audio-dma-delivery.md:1284-1651`, and its status line (`:3`),
on `main` at `fed63a53`. `HEAD` (`5062944d`) differs from it only in one
state-file line (R0454's ledger row), and the ADR is identical. The base ADR
(revision 4), A1 and A2 are context.

**Blindness.** I had no author reasoning beyond the repository. I read attempt
1 (`gate2_review_a3_attempt1.md`) as the record this attempt must dispose of.

**Evidence read.**
- ADR-0056 in full; `ANNEX_Reactivity_Mechanisms.md` §A.3;
  `0046-hal-audio-sink.md` (D2 and D5's completion note).
- `gate4_target_bootA_final.md`, `gate4_target_bootB_final.md`,
  `gate4_target_boot3.md`, `gate4_target_boot4.md`, the final run sheet, and
  raw captures 03–06 of R0454.
- R0447's captures 05–07; the polled captures of R0446, R0449, R0456 and
  R0459.
- `gate2_review_attempt2.md` (§6.3's models) and `gate2_review_attempt3.md`
  (the queue model and N-5).
- On `release/r0454-audio-dma-delivery` (`cfc7e36e`):
  - `am_audio_rpi4.c/.h`, `main.c` and `guest.c`;
  - `gate3_addendum_a2.md`, `test_pwm_dma_chain.c`, `CMakeLists.txt`.
- On `main`: `main.c` (the music stage, the Kickstart runner) and `guest.c`.
- `HISTORICAL_BOOT_MILESTONE_STATE.md` (`:12`, rows `:262`, `:280`, `:359`)
  and `tests/execution/busy.c`.

**Executed.**
- Every file:line, quotation, figure and count that revision 2 cites, opened
  (§3).
- Sweeps:
  - every `rs_step=` in every target log (25 values);
  - every `rs_step_min` in every target log (R0454's DMA captures only);
  - every host build of `am_audio_rpi4.c` (none).
- Two scratch models of the ADR's own law and constants, and arithmetic checks, described in
  Appendix A so they can be rebuilt. They are models, hypothesis-grade, and
  not evidence about silicon.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL on one BLOCKING finding, B-1. Attempt 1's two blocking findings are
disposed of. The core decision is endorsed. The lead derivation is correct,
and better supported than the amendment claims.**

- **What holds.**
  - The end-of-run step is compared with R0447's end-of-run band, on the
    premise of D8.2.
  - The clamp is kept.
  - The window is reported, not bound.
  - A heard wobble keeps item 5's disposition.
  - The lead derivation (35.5 units per ms) is right from the code on both
    paths. It also predicts, without fitting, two things the amendment does
    not use:
    - Kickstart's from-5 s minimum, from the status line's UART stall;
    - a plausible last-field lead, from the run-end snapshot (§4).
- **B-1 (§6.4).** A3.1 says the ratified model "predicted a pass" on the
  scale **and R-PO** (`:1339-1342`, `:1403-1404`). No model in the record
  covered R-PO:
  - attempt 3's queue model has a scale-like case and a Kickstart-like case
    only;
  - A2.2(3) itself says D8.5 "extended it to R-PO by pre-declaration"
    (`:1158`).
- **The main conditions.**
  - **C-1.** The window's **upper** extremes are D6's own settle, not host
    jitter. D6's law, applied to the since-prime maxima in the same capture
    lines, predicts them to within 1–6 units. R-PO's upper failure, 65,623
    above the band's 65,561, comes from its over-full start.
  - **C-2.** The polled third image is not like-for-like for the window's
    extremes. The prefill exists on the DMA path only.
  - **C-3.** The trigger `rs_dmax5` ≥ 164 cannot see the sawtooth it names.
    The lead trigger's false-positive statement leaves out the settle.
  - **C-7.** The live register records the slowdown row as fired. D8.6 is
    binding, and the A3 images carry R0459.
- **Once B-1 is repaired and C-1 to C-9 applied,** I expect to recommend PASS
  WITH CONDITIONS.

---

## 1. What revision 2 changes, and whether it needs its own ADR

- **What changes.**
  - One acceptance clause of a Platform Output ADR, D8.5's band clause.
  - The instruments that explain it: `rs_step_end`, `rs_out5`, `rs_dmax5`
    and three leads.
  - A build option for a polled reference image.
  - D8's disposition of a heard defect on two stages (C-6).
  - Nothing in D1–D7, and no machine state, CPU state or `src/machine`.
- **No new ADR (§7.5).** A3 corrects ADR-0056's own pre-declared reading, as
  A1 and A2 did. §28.3: carrying A3 in R0454 is right, and A3 now says so in
  A2's words (`:1299-1301`).
- **Boundaries:**
  - **§14.2 / §14.3 (layer responsibility, no leakage):** untouched.
  - **§14.4 (HAL):** the governor in `main.c` and the device
    `am_audio_rpi4` are both HAL-side, in `src/hal/rpi4`. The forced-polled
    image is a build variant, with precedent in `AM_ENGINE_PROFILE`.
  - **§15.6 (state ownership):** the device owns the snapshot and the lead
    statistics. The governor's deadline stays file-static in `main.c`
    (ADR-0016 C10). The pairing of a lead with a step is the device's, and
    must be specified (C-4).
  - **§16.2 / §16.3 (isolation, hidden coupling):** the lead goes through
    one explicit call, which must be declared in `am_audio_rpi4.h` (C-4).
    No hidden coupling.

## 2. Attempt 1's findings, disposed

| Attempt 1 | Revision 2 | Disposition |
|---|---|---|
| **B-1** ANNEX §A.3 misattributed | A3.2(4) `:1479-1485`: §A.3 "requires a damped loop, and names audible oscillation as the harm"; D8.1 judges the harm; damping rests on D6's law, with "No measured pass/fail check" | **DISPOSED**, as the remedy worded it. See m-4 on "every adjustment" (`:1494`). |
| **B-2** the record behind the change | N-5 `:1336-1338`; revision 4's response `:1339-1342`; the divergence and whole-run minimum `:1344-1356`; boots 3–4 and the 25 values `:1357-1362`; the mechanism `:1364-1392`; the argument `:1394-1419`; A3.3 `:1508-1516` | **DISPOSED IN SUBSTANCE**: remedy items 1, 2, 5 and 6 are done, and item 4 is done with an overclaim (C-5). **Item 3 is partial.** Of attempt 1's three candidate mechanisms, the sampling instant is derived, and the prints are subsumed without being named (m-2). R-PO's over-full start is dropped without disposition, and it explains R-PO's upper failure (C-1). The new account of the record misstates R-PO's model coverage (**B-1, new**). |
| **C-1** the band's composition and the premise | `:1321-1332`; the polled references `:1448-1451`; D8.2 `:1452-1454`; the band as ratified `:1317` | **DISPOSED**, except that the in-run-print difference is not stated (m-2). |
| **C-2** power and a discriminator | power `:1455-1469`; "a failure by a few units" `:1433`; instruments `:1583-1589`; triggers `:1559-1573` | **DISPOSED IN FORM.** The discriminators are defective (C-3, C-4(c)). |
| **C-3** D8.1 on R-PO; the disposition class | `:1478-1492`; run sheet `:1624-1630` | **DISPOSED.** It widens item 5's class to clicks and gaps, and D8's dispositions are not in the Amends list (C-6). |
| **C-4** `rs_step_end` from the snapshot | `:1429-1433`, `:1580-1582`, `:1600` | **DISPOSED.** The host check has no harness (C-4(b)). |
| **C-5** the polled reference as an alternative | (d) `:1540-1546`; "no record has measured" `:1504` | **DISPOSED IN FORM.** It is not like-for-like (C-2). |
| **C-6** the register row | magnitudes `:1554-1557`; owner `:1558`; named triggers `:1559-1573`; written "at A3's ratification" `:1552` | **DISPOSED.** The deferral to ratification is stated. The magnitudes mix settle and jitter (C-1), and the triggers are defective (C-3). |
| **C-7** A2.2(2)'s precedent | "on similar terms, not the same" `:1508-1516` | **DISPOSED.** |
| **C-8** stale text and owed annotations | Amends `:1303-1311`; A2's owed annotations `:1605-1608` | **DISPOSED.** D8's dispositions paragraph is missing (C-6). |
| **C-9** the re-read's composition | the tree and the diff `:1611-1614` | **DISPOSED.** The slowdown row's reading is stale (C-7). |
| m-1 Alternative (I) | `:1529-1531` | DISPOSED |
| m-2 the crystal | `:1445-1447` | DISPOSED |
| m-3 the tap citation | `:1440` (ADR-0046 `:146`, D5's completion note, which carries 3,546,895 / 64 = 55,420) | DISPOSED |
| m-4 §28.3 | `:1299-1301`, A2's words verbatim | DISPOSED |
| m-5 the options | `gate4_target_bootB_final.md:74-83`, verbatim | DISPOSED |
| m-6 "every D8 item passes" | `gate4_target_bootB_final.md:60-65` | DISPOSED |
| m-7 "exactly where R0447's did" | gone | DISPOSED |
| m-8 modelled against exact | `:1525-1528` | DISPOSED |
| m-9 the milestone objective | `:1646-1650`; state file `:12` | DISPOSED |
| m-10 "two clauses" | `:1423-1426`, `:1471` | DISPOSED |
| m-11 Gate 3's model | `:1297-1298` | DISPOSED |

## 3. Citation integrity (every revision-2 citation, opened)

| # | Revision 2 says | Source, as read | Result |
|---|---|---|---|
| 1 | 65,508 / 65,561 at `06-R0447…:13,16`; 65,508 / 65,541 at `07-…:9,12` | exact | ✓ |
| 2 | B runs heard crackle, `06-…:2-5`, `07-…:2-5`; 7 empties and 1,846 µs at `07-…:12` | exact | ✓ Calling boot 9's B a "control" is inexact (m-1) |
| 3 | N-5, `gate2_review_attempt3.md:225-227` | verbatim, cut before the parenthesis | ✓ |
| 4 | the model "stays at 65,509–65,522 from second 6" (`:139`, `:235-236`) | the scale-like case, prefill T | ✓ for the scale. Extended to R-PO by `:1339-1342` and `:1403-1404`: **B-1** |
| 5 | minima 65,456 (`05-…:99`), 65,460 (`06-…:99`), 65,408 (`06-…:156`), each = `rs_step_min` | exact | ✓ |
| 6 | end values 65,514 / 65,514 / 65,512 | `05-…:97`, `06-…:97`, `06-…:146` | ✓ |
| 7 | boots 3–4: 65,514 (`03-…:97`), 65,513 and 65,511 (`04-…:97,146`) | exact | ✓ |
| 8 | 25 end values, R0446–R0459, both paths; 65,541 / 65,548 / 65,561 heard crackle; 65,531 with 33 underruns | sweep: 25 exactly (19 polled, 6 DMA); 05-R0447 `:3-4,12`; 06 `:2-5,8` (LISTEN C heard clean, 33 underruns) | ✓ |
| 9 | 21 of 25 in 65,508–65,514 | R0446 ×4, R0447 ×2, R0449 ×4, R0454 ×6, R0456 ×3, R0459 ×2 | ✓ |
| 10 | the sample in `gov_present_and_track`, after compute and flip, before the throttle wait (branch `main.c:600-606`, `:646-652`) | the flip `:604`, the controller `:606`, the throttle loop `:653` | ✓ |
| 11 | the law `err × 41 / 64` in `am_audio_rpi4_elastic_field` | branch `am_audio_rpi4.c:797` | ✓ |
| 12 | 35.5 = 41/64 × 55.44; 1.7 samples for one field at −100 | 35.52; 100 / 65,536 × 1,110.6 pairs = 1.69 | ✓ |
| 13 | D8.5's Kickstart sentence (`:509-512`) | ADR `:509-510`, verbatim | ✓ |
| 14 | the tap 55,420.23 (ADR-0046 `:146`); the PWM 27 MHz / 487 | `:146` carries 55,420; branch `:142-143` | ✓ |
| 15 | nominal ≈ 65,511 | 65,510.89 | ✓ |
| 16 | the polled references 65,510 ×6, 65,512 ×2 | each line opened; all are the scale or R-PO | ✓ |
| 17 | 2.9 units = 0.08 ms of lead | 2.89 / 35.5 = 0.081 | ✓ |
| 18 | ANNEX `:117-118` | verbatim; the heading `:107` is §A.3 | ✓ |
| 19 | D8's dispositions (item 5 against item 1) | ADR `:534-537` | ✓ |
| 20 | A2.2(2)'s quotation | `:1143-1144` | ✓ |
| 21 | the 0.25 % and Alternative (I) | `:340-343`, `:639-641` | ✓ |
| 22 | 256 × 41 / 64 = 164, "the segment-sawtooth signature" of a field-to-field jump | arithmetic ✓; as a jump signature, mis-derived | **C-3** |
| 23 | register magnitudes; Kickstart 65,043–65,522 | `05-…:99,123`, `06-…:99,156` | ✓ |
| 24 | C-AD1's owner | ADR `:557-558` | ✓ |
| 25 | `busy.c:20`, "one audio channel playing a looped sample" | `tests/execution/busy.c:20` | ✓ |
| 26 | the ≈ 3 % slowdown row's trigger "`none` ≤ 134 or `+lut+audio` < 125" | the original trigger, `gate4_target_bootB_final.md:51-53`; the live row (state file `:280`) records it **FIRED in substance** | stale, not fabricated: **C-7** |
| 27 | the objective, state file `:12` | verbatim | ✓ |
| 28 | the options verbatim; "1 Regola alla lettera" | `gate4_target_bootB_final.md:73-83` | ✓ |
| 29 | "The flip's mailbox wait alone has measured 1,846 µs" (`07-…:12`) | the log carries `max_drain_gap_us=1846`, a maximum. The register row (`:262`) says "up to 1,846 µs"; A2.2(1) `:1093` says "worst" | carried as a maximum; the wording drops the qualifier (**C-5**) |

## 4. The lead derivation

**Correct from the code, on both paths.**
- `gov_deadline` maps the model's CCK count to the generic timer from `t0`
  (branch `main.c:586-595`). The field callback fires on the first step after
  the frame changes (`guest.c`, `on_field`). So at the controller's sample,
  production covers the audio up to `cck_now`, within one 64-CCK tap. The
  deadline is exactly that instant in wall time.
- Consumption runs at the PWM rate up to *now*. So:
  - the sampled queue = (the queue referred to the deadline) + 55.44 pairs
    per ms × (deadline − now);
  - the step moves by 35.5 units per ms of lead.
- "The real queue does not move with it" is right per field, at 1.7 samples
  for a −100-unit field. Read the amendment's "a constant" (`:1373`) as that
  deadline-referred queue: it is constant only once the loop has settled
  (C-1).
- **On the polled path** the observable is the ring alone. The flip's mailbox
  wait runs the drain, so the sample follows a drain. The uncounted FIFO
  content (≤ 32 pairs, ≤ ≈ 20 units) adds a small term (C-5).
- **The labelling is mostly fair:**
  - "a hypothesis for these readings" (`:1391`) is right;
  - "exact" (`:1392`) holds for the sensitivity, and only up to ±1 unit of
    truncation, the FIFO term, and ring drops for the linear relation;
  - "predicts the observed dips without fitting them" (`:1415-1416`)
    overclaims. The derivation fixes the sensitivity, and the dips are then
    inverted into lead differences (C-5).

**Two predictions from the ADR's own constants and captures, not fitted,
which the amendment could use.**
- **Kickstart's from-5 s minimum.** R0449's status line prints about 190
  characters (A2.2(1), `:1114`), inside a field's compute (`guest.c`, the
  status check in the step loop).
  - The 32-entry TX FIFO (`:1089-1091`) leaves about 158 characters of wait:
    13.7 ms, plus the health query's round-trip of up to 1.85 ms.
  - At 35.5 units per ms that is a dip of 487–553 units, to 64,958–65,026.
  - The captures read `rs_step_min5` = 65,043 and the since-prime `rs_step_min`
    = 64,992 (`05-…:123`): dips of 469–520 units.
- **The last field's lead, from the run-end snapshot.**
  - `final_fill` is the same observable, taken at a known instant, the run
    end (branch `am_audio_rpi4.c:663`; `guest.c` `run_end()` right after the
    loop).
  - R-PO reads 2,110 (`06-…:157`). Its end step 65,512 implies a sampled
    queue of 2,265–2,266. The difference, 155 pairs, is a last-field lead of
    ≈ 2.8 ms.
    - This assumes the run ends about 423 CCK after a field boundary (1,897
      fields of 71,051 CCK from reset).
    - At a capacity of 1.22 (`06-…:144`), compute and present leave about
      3.6 ms per field. The two figures are of the same order.
  - The scale gives 2.4 ms plus the share of the partial last field.

**The implied figures.**
- 54–58 units correspond to 1.5–1.6 ms, and 104 units to 2.9 ms. The
  arithmetic is right.
- The figures are relative to the last field, and they are **lower bounds**
  if the lowest field lies early in the window, where the settle lifts the
  step (C-1).
- **The 1,846 µs comparison is fair only as a bound.** It is R0447 boot 10's
  longest drain gap, attributed to the flip by the F/B contrast (29 µs
  against 1,846 µs), on the flip as it stood before R0456.
  - It can cover the scale's 1.5–1.6 ms.
  - It cannot cover R-PO's 2.9 ms, which needs a compute-time share as well.
    The text does not say so.

## 5. Changing a criterion after a failed reading

**The disclosure is now nearly complete.**
- N-5 and revision 4's response are cited.
- The divergence is stated, and the "slow settle" wording is withdrawn.
- The seen data are disclosed in full: boots 3–4, 25 values, and the 21/4
  split.
- The options are recorded verbatim. Option 1, which Francesco chose, was
  itself "serve un A3 e un'altra sessione sul Pi".
  - So the course A3 takes is the one the owner chose, not a way around his
    choice.
- **What is still wrong or missing:**
  - The R-PO model coverage (B-1).
  - The settle account of the upper extremes, with R-PO's over-full start.
    The record carried that start as a hypothesis (A2.1 `:1057-1061`;
    attempt 1 §4(c)) (C-1).
  - N-5(b) had already named the compute-end mechanism, "the same happens on
    today's ring-only path" (`gate2_review_attempt3.md:237-241`) (m-3).
  - The in-run-print difference (m-2).

**The outcome-independent argument is sound in substance.**
- The lead mechanism is structural, and it follows from the code's
  constants.
- The settle residual after 250 fields is structural too: a factor of 0.065
  of the since-prime excursion, by D6's own gain.
- Neither depends on where the final session's values fell.
- It stops short of a rationalisation because of three things:
  - the derivation predicts measurable quantities (the Kickstart dip, the
    last field's lead);
  - instruments are pre-declared to refute it;
  - the new binding clause's weakness is disclosed. Clause 1 is met by all
    25 recorded end values, crackling runs included (`:1359-1362`,
    `:1459-1462`).
- **Three repairs are needed:**
  - "rescues nothing" (`:1412`) should be cross-referenced to that
    disclosure (m-10);
  - "predicts … without fitting" should be restated (C-5);
  - the trade must be carried into Decision 1 (C-9).

**"Structurally mis-aimed, on similar terms" is honest, and truer than
written.**
- The window's lower extremes measure host lead jitter.
- Its upper extremes measure the tail of D6's settle from each stage's start
  state.
- Neither is the question "has the loop settled to R0447's end-of-run band?"
- On R-PO the ratified binding rested on no model at all (B-1).

## 6. Test design

**Clause 1.**
- The power is stated honestly (`:1455-1469`), and so is the fragility.
- Two refinements (m-9):
  - **It is asymmetric.** It detects a downward shift of the equilibrium of
    ≈ 3 units, but an upward shift only of ≈ 50 units (0.08 %).
  - **The end sample is one deterministic field** of a deterministic
    workload. Its fragility is per image, not per boot: 21 of 25 values fall
    within 7 units. A change to that field's host work, such as the new
    per-field instruments or a layout change, moves it.
- **A missing alternative: the window mean (C-8(f)).**
  - It is the statistic A3.2(1)'s transfer argument is actually about.
  - It does not depend on lead.
  - By D6's law the settle raises it by ≈ 6–7 units on both stages. That is
    margin above the floor.
  - Its run-to-run noise is negligible.

**Item 5's disposition for a heard defect.**
- It keeps the *class* of the protection. It does not keep its *power*:
  - an instrumented threshold becomes a listener's judgement of a scale and
    a looped sample;
  - no source in the record fixes the audibility of 0.1–0.3 % excursions,
    and this review asserts none.
- A3 says "No measured pass/fail check covers it" (`:1484`). That trade
  belongs in Decision 1 (C-9).
- The wording moves clicks and gaps into item 5's class as well, and D8's
  dispositions are not amended in the list (C-6).

**The instruments and triggers.**
- Their numbers are derived, not magic (§7.2): 164 = 256 × 41 / 64, and
  28 µs = 1 / 35.5 ms. Two are mis-applied (C-3):
  - **`rs_dmax5` ≥ 164.**
    - A segment sawtooth sampled once per field moves by a fixed phase per
      field: frac(20.032 / 4.6175) = 0.338 of a segment.
    - Its field-to-field jumps are therefore ≈ +86.6 and −169.4 samples,
      that is ≈ 55 and ≈ 108 units. 164 is its peak-to-peak range, and a
      jump reaches it only when a multi-millisecond lead excursion adds to
      it.
    - Under A3's own hypothesis, a *correct* R-PO run has a single-field dip
      of 104, so a jump of ≈ 104 or more.
    - The maximum therefore cannot tell a correct run from the regression it
      names. A model with assumed jitter gives:
      - P(fire | sawtooth) ≈ 0 without dips;
      - ≈ 0.13 on the scale with rare dips;
      - ≈ 0.7 on R-PO with rare dips.
  - **`lead_at_min5_us` ≠ `lead_min5_us`.** The stated false positive, leads
    within 28 µs (`:1563-1564`), leaves out three things:
    - the settle's residual, ≈ +16 units at the scale window's start and
      ≈ +106 at R-PO's. These are ≈ 0.45 ms and ≈ 3 ms of lead equivalent,
      decaying with τ ≈ 1.85 s;
    - ties in the integer step;
    - on image 3, the FIFO term. There the trigger is also moot: by D6's law
      the minimum on the polled scale sits at the window's first field (C-2).
  - **The lead's sign, units and pairing are undefined** (C-4(a)). A lead is
    negative on any field that overruns its deadline:
    - the R-PO dip implies about −0.1 ms;
    - Kickstart's status fields imply about −10 ms.
  - **`rs_out5`** counts per-field values against an end-of-run band, the
    comparison A3.1 argues is mis-aimed. On a correct run it can count a
    large share of the window, and A3.4 gives it no use (C-4(c)).
- **Rejecting (e) is sound.** Two runs' maxima of equal distributions compare
  as a coin toss. The different start states (C-2) make it sounder still.

**The Gate 3 scope** is inside the HAL (§1). It is incomplete:
- no host build of `am_audio_rpi4.c` exists:
  - the only audio host unit is `test_pwm_dma_chain.c`, which covers
    `am_pwm_dma_rpi4.c`;
  - A2's `rs_step_min5`/`max5` were never host-checked
    (`gate3_addendum_a2.md`);
  - `print_d8_line` is target-only;
- no mutation set is named (C-4(b), m-11).

**The re-read.**
- It is one sitting, which is right, and the extra boot is costed and put to
  Francesco.
- Three gaps:
  - it takes the slowdown row as unfired (C-7). A D8.6 failure from image
    layout would spend the scarcest resource on a question unrelated to
    delivery;
  - it does not say which of image 3's readings bind (m-6);
  - it does not give the markers that bound R-PO's paced run (m-7).

## 7. Completeness and consistency

- **The Amends list** (`:1303-1311`) covers the passages attempt 1 named. It
  misses **D8's dispositions paragraph** (`:533-538`), which A3.2(4) changes.
  "Unchanged: every other D8 item" (`:1315`) then contradicts A3.2(4) (C-6).
- **Alternative (a)** (`:1521-1524`) and **A3.1** (`:1395-1397`) repeat the
  jitter-only account (C-1).
- **(c)** states "the observed dips are single-field lead excursions"
  (`:1533-1534`) as fact. A3.1 labels it a hypothesis (C-5).
- **The images.** R0459's music stage is in every test image: `main.c:1268`
  lies outside `#ifdef AMINDS_KICKSTART` (`:1312`). Image 2 carries it too
  (m-5).
- **The register row** has an owner and three named triggers. Its magnitudes
  need the settle and jitter split (C-1). The row that the derivation itself
  creates, host timing in the output's pitch on both paths, is missing
  (C-8(g)).
- **The status line** (`:3`) is accurate.

## 8. Priority order (§7.3)

- **Historical Fidelity.** A3's own derivation shows that host timing
  modulates the output's pitch through the controller, on both paths:
  - 0.08–0.16 % for a field on the scale and R-PO;
  - 0.72 % for a field at each Kickstart status print (65,043 against
    65,512). Paula is silent there today, but later software may not be.

  A3 removes the only instrumented bound on it, and records no residual. It
  must record one (C-8(g)). Removing the lead term at its source is a
  D6 / ADR-0052 D3 change to a validated Platform Output behaviour, and
  belongs in its own release (§28.3).
- **Architectural Correctness.** Like-for-like clause 1 is correct test
  design.
- **Maintainability and Reproducibility.** The instruments are modest. The
  end sample is reproducible per image.
- **Performance.** The per-field cost is a timer read, which is negligible.
  The slowdown row bears on D8.6 (C-7).

---

## 9. Findings

### BLOCKING

**B-1 — A3.1 attributes to the ratified record a pass prediction for R-PO
that the record does not carry (§6.4).**
- **Evidence.**
  - `:1339-1342`: "Revision 4 kept the comparison on purpose, on a model that
    predicted a pass. It … made the band binding on the scale and R-PO. The
    model then 'stays at 65,509–65,522 from second 6' (`:139`,
    `:235-236`)."
  - `:1403-1404`: "The ratified model had no per-field jitter on the scale
    and R-PO. That is why it predicted a pass."
  - Attempt 3's queue model has two cases: "scale-like" (prefill T−256 and
    T) and "Kickstart-like" (`gate2_review_attempt3.md:136-140`).
  - Attempt 2's model (§6.3(2), `gate2_review_attempt2.md:302-314`) is a
    generic stage start from empty or from the prefill.
  - The ADR's own A2.2(3) says: "R0447 measured its band on the scale alone.
    D8.5 extended it to R-PO by pre-declaration" (`:1157-1158`).
- **A reading considered and rejected.** Attempt 3's scale-like case uses
  c = 1.29, R-PO's capacity at the time, so one might read it as covering
  R-PO. It does not:
  - it starts from the prefill;
  - R-PO's paced run starts over-full: `ring_dropped=194` and `rs_step_max`
    = 66,847 (the clamp) at the prime (`06-…:146,156`; A2.1 `:1057-1061`);
  - "65,509–65,522 from second 6" is not a prediction for that stage.
- **Why it matters.** The claim explains why the ratified clause failed, and
  that is the heart of the correction-or-reshape question. For R-PO the
  record says something else: an unmodelled extension, whose upper-side
  failure is a settle from a known stage artefact (C-1).
- **Classification.** Blocking regardless of weight, per the 2026-09-06
  ruling.
- **Remedy.** State that:
  - the ratified model covered a scale-like and a Kickstart-like case, and
    predicted 65,509–65,522 from second 6 on the scale;
  - R-PO's binding was a pre-declared extension with no model (A2.2(3)
    `:1157-1158`);
  - R-PO's paced run starts over-full (A2.1's hypothesis) and was never
    modelled.

  Delete "and R-PO" from `:1403`, or restate the sentence for the scale
  alone.

### CONDITIONS

**C-1 — The upper extremes are D6's settle, and R-PO's upper failure is its
over-full start.**
- **Evidence.**
  - Under D6's law the per-field gain is 0.01086, so 250 fields decay an
    excursion by a factor of 0.0653.
  - **The scale.** From the since-prime maxima, 65,750 and 65,749 (`05-…:99`,
    `06-…:99`), the law predicts ≈ 65,527 at the window's first field. The
    captures read `rs_step_max5` = 65,528 and 65,529.
  - **R-PO.** From a whole queue full at the paced run's start (ring 4,096
    plus the chain), the law gives 66,847 at the prime, as read, and 65,617
    at 6 s. The capture reads 65,623.
  - These are models of the ADR's law (Appendix A). The agreement, 1–6
    units, is close.
- **What this contradicts.**
  - A3.1 `:1395-1397`: "The window's extremes are dominated by the per-field
    jitter … not of D6's damping".
  - Alternative (a), `:1521-1524`.
  - The register row lists the magnitudes as one population (`:1554-1557`).
- **Remedy.**
  - In A3.1, attribute each extreme:
    - the lower extremes to lead dips;
    - the upper to the settle's tail;
    - R-PO's 65,623 above the band to its over-full start. A2.1's hypothesis
      is now quantitatively consistent with the law.
  - Split the register row's magnitudes the same way.
  - Dispose of R-PO's start state. Either:
    - Gate 3 re-primes the audio device between the capacity run and the
      paced run, as the scale's stage start does; or
    - it is registered with an owner and a trigger.
  - Label the check as a model.

**C-2 — Alternative (d) is not like-for-like for the window's extremes.**
- **Evidence.**
  - D3's prefill is the DMA path's alone (branch `am_audio_rpi4.c:228-232`).
    The polled path starts from an empty ring (`:320-321`).
  - By D6's law, the polled scale from empty reads ≈ 65,456–65,462 at 6 s:
    an approach from below that alone equals the DMA path's dip.
  - R-PO's polled paced run starts over-full with the ring alone
    (`ring_dropped` 261–276 in R0449/R0456). That is ≈ 65,555 at 6 s, against
    the DMA path's ≈ 65,617.
  - A disclosed limit of the model: it predicts the polled scale's end at
    10 s as 65,504–65,505, and six captures read 65,510. Treat its figures
    as orders of magnitude.
- **Remedy.**
  - State the different start states and their settle residuals.
  - Name the like-for-like jitter reference as a statistic that the settle
    does not move:
    - field-to-field jumps;
    - the lead distribution;
    - or the lead-corrected series of C-3.
  - Have the owner derive the bound on that statistic. Alternatively, give
    image 3 the DMA path's start state.
  - Rewrite "the like-for-like window reference" (`:1545`, `:1570`)
    accordingly.

**C-3 — Two triggers cannot discriminate what they name.**
- **(a) `rs_dmax5` ≥ 164** (`:1538-1539`, `:1566`).
  - The sampled sawtooth's jumps are ≈ 55 and ≈ 108 units, fixed by the
    field-to-segment ratio (§6).
  - A correct run's own single-field dips reach ≈ 104 on R-PO.
  - **Remedy.** Re-derive the signature from the ratio. The sawtooth makes
    *every* field jump by ≥ ≈ 55 units; a correct run does so only at its
    dips. So a count of fields with |Δ| at or above a threshold derived from
    256 × 0.338 × 41 / 64 discriminates by a factor of tens. The alternative
    is a threshold on the lead-corrected series.
- **(b) The lead trigger** (`:1561-1565`). Its false-positive conditions omit
  the settle term, integer ties and the polled FIFO term, and it is
  inapplicable to image 3's scale.
  - **Remedy.** Restate the conditions. Preferably, add the
    **lead-corrected** per-field quantity:
    - fill − lead × 55,441.5 pairs/s, from the code's constants;
    - its from-5 s extremes and its largest jump.

    If A3.1's derivation is right, this series is the slow settle plus
    ≈ 1–2 units a field. If it is wrong, the series is as ragged as the raw
    step. It is a sharper refutation test than the identity of two fields.

**C-4 — The instrument contract and its host checks are under-specified.**
- **(a) The lead's contract.** Specify:
  - **signed** microseconds;
  - the call, declared in `am_audio_rpi4.h`;
  - that the handed-over lead pairs with the step just set, and what happens
    when the step ties the minimum;
  - behaviour on unpaced fields (no lead, not counted);
  - whether `rs_dmax5`'s first difference crosses the window's edge.
- **(b) The harness.** A3.5's host checks (`:1599-1604`) need a host build
  of `am_audio_rpi4.c`, and none exists:
  - its producer and snapshot touch MMIO;
  - "an empty snapshot prints `none`" tests target-only `main.c`.

  Name the harness: for example, `test_pwm_dma_chain.c`'s `#include`
  pattern with MMIO redirected. Or restate the checks at a level that builds,
  and move the print check to the boot-image or static check.
- **(c) `rs_out5`.** State what it feeds, or drop it. A3.2(3) says "What they
  feed is set out in A3.4" (`:1476`), and A3.4 uses no `rs_out5`.

**C-5 — The evidence is presented as stronger than it is, in four places.**
- "which predicts the observed dips without fitting them" (`:1415-1416`).
  - **Remedy.** "It fixes the sensitivity, 35.5 units per ms. The dips then
    imply lead differences of 1.5–2.9 ms, and the re-read measures them."
  - Add the two non-fitted corroborations of §4, labelled.
- "exact" (`:1392`). **Remedy:** "exact for the sensitivity; the linear
  relation holds within ±1 unit of truncation, the uncounted FIFO (≤ 32
  pairs; ≤ ≈ 20 units on the polled path), ring drops, and the settle".
- "The flip's mailbox wait alone has measured 1,846 µs" (`:1388-1390`).
  - **Remedy:** "up to 1,846 µs, R0447 boot 10's longest drain gap, isolated
    to the flip by the F/B contrast, on the flip as it stood before R0456".
  - Add that it can cover the scale's 1.5–1.6 ms but not R-PO's 2.9 ms,
    which needs a compute-time share.
  - Mark the implied leads as lower bounds if the lowest field lies early in
    the window.
- (c)'s "the observed dips are single-field lead excursions" (`:1533`).
  **Remedy:** mark it as the hypothesis.

**C-6 — A3.2(4) amends and widens D8's dispositions without listing them.**
- **Evidence.**
  - `:1486-1490` gives "a click, a gap or a pitch wobble" heard on the scale
    or R-PO item 5's disposition.
  - D8 `:536-537` puts every item-1 failure in the "defect to find before
    any freeze" class.
  - Attempt 1's C-3 concerned oscillation only.
  - The Amends list (`:1303-1311`) omits the dispositions, and `:1315` says
    every other D8 item is unchanged.
- **Remedy.**
  - Add D8's dispositions paragraph to Amends, and annotate it at Gate 3.
  - State the widening to clicks and gaps as a decision, with its reason, or
    narrow it to wobble.
  - State that Kickstart's D8.1 stays in item 1's class.

**C-7 — The re-read's performance reading ignores the live slowdown row.**
- **Evidence.**
  - A3.5 `:1633-1634` gives the row's trigger as unfired.
  - The live register (`:280`) records "FIRED in substance by the R0459
    image's R0375 reading → a measurement activity … to separate layout from
    model cost before any further performance claim". R0375 read 3.21×,
    against 3.40×: −5.6 %.
  - D8.6 is binding: capacity ≥ 115, and boot B read 122, a margin of 6 %.
  - The A3 images carry R0459 (`:1611-1612`).
- **Remedy.**
  - Reconcile A3.5 with the live row.
  - Run the row's host A/B before the images are staged.
  - Pre-declare how a D8.6 reading under 115 is disposed if the A/B
    attributes it to layout. Under A2.3 "a failure is a failure"; A3 must say
    whether that stands here.

**C-8 — Two alternatives, and one residual, are missing.**
- **(f) The window mean.** It is lead-insensitive, it is the quantity
  A3.2(1)'s transfer argument concerns, and it sits ≈ 6–7 units above the
  equilibrium by D6's law. Report it; dispose of it as a binding candidate,
  with its reason.
- **(g) Remove the lead term at its source.** Sample the queue at a fixed
  lead, or lead-correct the observable. This changes a ratified behaviour on
  both paths, so it is outside A3 (§28.3). Record the residual it leaves:
  - the output's pitch carries host timing: ≈ 0.16 % for a field on R-PO,
    and ≈ 0.72 % at a Kickstart status print;
  - owner: the next Platform Output audio release;
  - trigger: a tonal stage with in-run prints, or a wobble heard (§7.3; the
    residual rule).

**C-9 — Decision 1 must carry its trade.**
- **Evidence.** The summary at `:1637-1642` omits two facts:
  - after A3, no measured pass/fail check bears on sub-clamp modulation on
    the DMA path until the register row's bound exists, and Francesco's ear
    is the binding guard;
  - the new binding clause is met by every recorded end value, crackling
    runs included.
- **Remedy.** State both. Decision 2 should also state image 3's limits
  (C-2).

### MINOR

- **m-1.** "the B control runs" (`:1330`). Boot 9's B was the treatment, "B
  = paced WITH the flip" (`06-…:10`). Only boot 10 names B a control.
- **m-2.** Attempt 1's C-1 residue: R0447's band runs had no in-run prints,
  and today's scale has ten. Under A3.1's own mechanism, each line (38–40
  characters, 6–8 past the 32-entry FIFO) shortens that field's lead by
  ≈ 0.5–0.7 ms, a dip of ≈ 18–25 units. That is part of the scale's dips,
  not all of them. State it.
- **m-3.** Cite N-5(b) (`gate2_review_attempt3.md:237-241`) beside D8.5's
  Kickstart sentence. It named the compute-end mechanism "on today's
  ring-only path".
- **m-4.** "every adjustment (the step and its window)" (`:1494`).
  `rs_fields` saturates at 250 (branch `am_audio_rpi4.c:813`). Say that the
  adjustment count is the field count, and that the window reports
  magnitudes.
- **m-5.** Image 2 also carries the music stage (§7). Correct `:1617`. It
  also runs 30 s of audio before R-PO's thermal control.
- **m-6.** Say that every item image 3 prints is report-only: `:1622-1623`
  reads as covering it. Image 3's delivery line must say the mask was forced
  by the build, not offered empty by the firmware (§7.2).
- **m-7.** The run sheet should name the markers:
  - the paced run starts after the second `[pacing run]` line;
  - the busy+output and capacity runs are unpaced, and are not D8.1
    objects.

  A click heard on the paced run now carries item 5's disposition. Name D8.7
  on the run sheet too, as A2.3 did.
- **m-8.** "the spread of four samples" (`:1401`). The band's width comes
  from runs shifted by gaps. Its clean edge is two samples at 65,508.
- **m-9.** Add clause 1's asymmetry, and its per-image, not per-boot,
  fragility (§6).
- **m-10.** Cross-reference "It rescues nothing" (`:1412`) to `:1359-1362`.
- **m-11.** Name a mutation set for the new host checks, per A1.3's
  precedent. For example:
  - the live `rs_step` in place of the snapshot;
  - an unsigned lead;
  - `<=` against `<` in the minimum's update;
  - the first difference across the window's edge.

---

## 10. What this sends backward

- **Gate 0 scope:** unchanged.
- **Gate 1:** revision 3 of A3, applying B-1, C-1 to C-9 and m-1 to m-11.
  - C-1 to C-3 need analysis text and re-derived triggers. The models in
    Appendix A may be rebuilt or cited as the reviewer's.
  - The rest is wording.
- **Gate 3's scope grows by:**
  - the harness (C-4(b));
  - the lead's contract (C-4(a));
  - the re-derived triggers (C-3);
  - if chosen, the lead-corrected series, the window mean, and R-PO's
    re-prime (C-1, C-3, C-8);
  - D8's dispositions annotation (C-6).
- **Before the images:** the slowdown row's host A/B (C-7).
- **The sitting** stays one sitting, with the markers of m-7.

## 11. Verdict

**FAIL: B-1 (§6.4), a misattribution of the ratified record's model coverage
to R-PO.**
- **The decision's core is endorsed:**
  - the end-of-run step against R0447's end-of-run band, read with D8.2;
  - the clamp kept;
  - the window reported with instruments;
  - a heard wobble in item 5's class.
- **The lead derivation is correct on both paths.**
- **The next attempt** can be a mechanical verification pass once B-1 is
  repaired and C-1 to C-9 applied.
- This is a recommendation for Francesco's decision, not a gate-pass.

---

## Appendix A — The reviewer's scratch models (removed; described so they can be rebuilt)

These are models of the ADR's own law and constants. They are hypothesis-grade
and not evidence about silicon.

1. **The loop model.**
   - Per field, Δt = 71,051 / 3,546,895 s.
   - Production is 3,546,895 / 64 per second; consumption is 27e6 / 487 ×
     step / 65,536.
   - step = 65,536 + clamp(trunc((q − T) × 41 / 64), ±1,311). The lead is
     held constant.
   - Results:

     | Start | At 1 s | At 6 s | At 10 s |
     |---|---|---|---|
     | DMA from the prefill (q₀ = T = 2,304) | 65,526 | 65,512 | 65,511 |
     | R-PO over-full (q₀ = 4,096 + 1,792, T = 2,304) | 66,847 | 65,617 | 65,524 |
     | Polled from empty (T = 2,048 / 2,304) | — | 65,462 / 65,456 | 65,505 / 65,504 |
     | Polled over-full ring (q₀ = 4,096) | — | 65,555 | — |

   - **Disclosed misfits:**
     - the polled scale at 10 s reads 65,510 on six captures, against the
       model's 65,504–65,505;
     - the model does not reproduce the DMA scale's since-prime maximum of
       65,750. So C-1's scale figure uses the decay from the *observed*
       maximum instead: 0.0653 over 250 fields.
2. **The sawtooth model.**
   - Samples fall at k × T_field − L_k, with L_k ~ N(3 ms, σ). In 1 % of
     fields L_k drops by U(0, 2.9 ms).
   - The ring-only regression adds 256 × frac(t / T_segment).
   - Largest field-to-field |Δ step| over 200 and 1,600 fields, 200 runs
     each:

     | Case | Median | P(≥ 164), 200 fields | P(≥ 164), 1,600 fields |
     |---|---|---|---|
     | Pure sawtooth | ≈ 108 | 0 | 0 |
     | Sawtooth with dips | ≈ 108 (200 fields) to ≈ 218 (1,600 fields) | 0.12–0.14 | 0.68 |
     | Correct run | ≈ 72–104, on the assumed jitter | — | — |

3. **Arithmetic checks.**
   - Kickstart's status-line stall: (190 − 32) × 10 / 115,200 s = 13.7 ms,
     giving a dip of 487–553 units.
   - The run-end snapshots:
     - scale, 2,269 − 2,133 = 136 pairs, ≈ 2.45 ms;
     - R-PO, 2,265–2,266 − 2,110 = 155–156 pairs, ≈ 2.8 ms.
   - The sweeps of §3.
