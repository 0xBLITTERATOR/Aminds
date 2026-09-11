# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A3, attempt 1 (blind)

**Model and effort, as configured (§7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default. This is not the Machine Timing design phase (closed 2026-08-24), so
no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json`: a `permissions` block only, no
  model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  no `effortLevel` key.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope.** "Amendment A3 (R0454, PROPOSED 2026-09-11)",
`docs/adr/0056-audio-dma-delivery.md:1284-1400`, and its status line (`:3`),
on `main` at `a23e8bfb`. The base ADR (revision 4), A1 and A2 are context.

**Blindness.** No author reasoning was available beyond the repository. The
earlier Gate 2 reviews of ADR-0056 were read as record, because A3 amends the
clause they shaped. None of them reviewed A3.

**Evidence read.**
- ADR-0056 in full; ANNEX_Reactivity_Mechanisms.md §A.3 (and its preamble).
- `gate4_target_bootA_final.md`, `gate4_target_bootB_final.md`,
  `gate4_target_boot3.md`, `gate4_target_boot4.md`,
  `tests/target/session_run_sheet_final.md`, and the raw captures 03–06.
- R0447's `06-R0447_target.log` and `07-R0447_target.log` (with their
  headers), and `05-R0447_target.log`.
- The polled-path captures of R0446, R0449, R0456 and R0459.
- `gate2_review_attempt1.md` and `gate2_review_attempt3.md` (ADR-0056
  revision 1 and 3 reviews).
- `src/hal/rpi4/am_audio_rpi4.c` on `main`; `am_audio_rpi4.c`, `main.c`
  and `guest.c` on `release/r0454-audio-dma-delivery` (`cfc7e36e`).
- ADR-0056 revisions 1 and 2 (`0dac52cd`, `cac07a11`), for the band
  clause's origin; commit `7b8c569c` (the disposition).
- HISTORICAL_BOOT_MILESTONE_STATE.md (current position, R0454's row).
- The Manifest: §§6.4, 7.2, 7.3, 28.3. GATE0_RESEARCH_PROTOCOL.md, Family A.

**Executed.**
- The arithmetic of A3.2(1) and of the loop (below).
- Sweeps: every `rs_step=` in every target log (25 end-of-run readings);
  every `rs_step_min` in every target log; every in-place amendment
  annotation in ADR-0056; every occurrence of the band's figures.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL: two BLOCKING findings, B-1 and B-2. The core of the decision is
sound and is endorsed in principle.**

- **What holds.** R0447's band is made of end-of-run values. The settled
  (mean) step is fixed by the two clocks and is the same on both paths:
  nominally 65,510.89, and the PWM registers are identical on both paths.
  Comparing the end-of-run step with an end-of-run band is like with like.
- **B-1 (§6.4).** A3 calls audibility, judged by ear, "the ANNEX's own
  criterion". ANNEX §A.3's criterion is that the loop "must be damped".
- **B-2 (integrity of the change).** A3 presents "two different statistics"
  as a defect that the final session revealed. The record shows otherwise:
  - The same comparison was flagged at Gate 2 attempt 3 (N-5).
  - It was kept, deliberately, on a model that predicted a pass.
  - The target then diverged from that model. The whole-run minimum came
    after 5 s, below the equilibrium, although the approach is from above.
  - A3 does not disclose this. It calls the excursions "a slow settle", and
    its disclosure of the data already seen is incomplete.
  - Without these facts the owner cannot tell a correction from a reshape.
    With them, A3 can make a real outcome-independent argument (B-2's
    remedy).
- **Conditions C-1 to C-9.** The main ones:
  - clause 1's statistical power, stated (C-2). Every one of the 25
    end-of-run readings in the repository lies inside the band, including
    three from configurations Francesco heard crackle;
  - a discriminator for the window, so that D6's regression cannot pass
    unseen (C-2);
  - D8.1 has never been read on R-PO (C-3);
  - `rs_step_end` taken in the run-end snapshot (C-4);
  - the polled window reference is measurable in the same sitting (C-5).
- **Once B-1 and B-2 are repaired and C-1 to C-9 applied,** I would expect to
  recommend PASS WITH CONDITIONS.

---

## 1. What A3 changes, and whether it needs its own ADR

- **What changes.** One acceptance criterion of a Platform Output ADR:
  D8.5's band clause, as made readable by A2.2(3). There is also one
  instrument field (`rs_step_end`).
  - No decision D1–D7 changes.
  - No machine state, no CPU state, no component relationship.
- **No new ADR.** An amendment to ADR-0056 is the right vehicle (§7.5): A3
  corrects ADR-0056's own pre-declared reading, as A1 and A2 did. A separate
  ADR would split one decision's acceptance from the decision.
- **Boundaries.**
  - §14.2 / §14.3 (layer responsibility, no leakage): untouched. Nothing
    enters `src/machine`.
  - §14.4 (HAL): the new value is HAL-internal device state, printed by
    `main.c` from the device's snapshot. This is D8's existing pattern.
  - §15.6 (state ownership): the snapshot must stay owned by
    `am_audio_rpi4`. A3.5 as written does not place the new value in that
    snapshot, and on Kickstart a value read at print time is not the
    run-end value; see C-4.
  - §16.2 / §16.3 (isolation, hidden coupling): no new coupling.
- **§28.3.** Carrying A3 in R0454 is defensible: the criterion is R0454's
  own, unfrozen, and not yet met. A3 should say so, as A2 did (m-4).

## 2. Citation integrity (every A3 citation, opened)

| # | A3 says | Source, as read | Result |
|---|---|---|---|
| 1 | 65,508 and 65,561 at `06-R0447…:13,16` | :13 `rs_step=65508` (LISTEN A, no flip); :16 `rs_step=65561` (LISTEN B, with the flip) | values exact; see C-1 for what B is |
| 2 | 65,508 and 65,541 at `07-R0447…:9,12` | :9 LISTEN F `rs_step=65508`; :12 LISTEN B (control) `rs_step=65541`, `fifo_empty_drains=7 max_drain_gap_us=1846` | values exact; see C-1 |
| 3 | "the step each LISTEN run printed at its end" | the LISTEN line prints the controller's last value after the run (`main.c` branch :1358–1359); R0447 printed no window | correct |
| 4 | scale from-5 s 65,456–65,528 (A), 65,460–65,529 (B); end-of-run 65,514 on both | `05-…:97,99`; `06-…:97,99`; bootA_final :41–42, :52–54; bootB_final :18–19, :23–24 | exact |
| 5 | R-PO 65,408–65,623, end-of-run 65,512 | `06-…:146,156`; bootB_final :18–19, :25 | exact |
| 6 | "The controller settles." | ADR :505 | exact |
| 7 | ANNEX §A.3 quotation | ANNEX :117–118 | verbatim |
| 8 | "That is the ANNEX's own criterion" (by-ear audibility) | ANNEX :117–120: "must be damped … every adjustment and every underrun is counted and reported" | **misattributed: B-1** |
| 9 | tap 3,546,895 / 64 = 55,420.23 (`AM_AUDIO_RPI4_TAP_HZ_X100`) | `am_audio_rpi4.c` main :132, branch :142 | value exact; the macro is never used (m-3) |
| 10 | PWM 27 MHz / 487 = 55,441.5 (`PWM_RANGE`, DIVI 2) | main :131, :133; branch :141, :143 | exact (55,441.48) |
| 11 | "the same register values on both paths" | one init serves both paths: `CM_PWMDIV` DIVI 2 from `SRC_OSC`, `RNG1`/`RNG2` = 487 (branch :357–386; main :218, :239–241). The DMA path adds `PWM_DMAC` only | correct |
| 12 | 65,536 × 55,420.23 / 55,441.5 ≈ 65,511 | 65,510.89 | correct |
| 13 | "before the crystal's tolerance and the pacer's residual" | no source; the two clocks may share one crystal | m-2 |
| 14 | clamp 64,225 / 66,847 (A2.2(3)) | ADR :1161–1165; 65,536 ± 1,311 | exact |
| 15 | "D8.1 already binds on every stage" | ADR :495–497 lists all three stages | textually right; never exercised on R-PO (C-3) |
| 16 | A2.2(2)'s quotation | ADR :1143–1144 | verbatim (cut at a comma) |
| 17 | "on the same terms" as A2.2(2) | A2.2(2)'s terms: "structurally unmeetable" (:1143; G4T-A2 :1045–1046) | inexact analogy: C-7 |
| 18 | the final session's end values 65,514, 65,514, 65,512 | as row 4–5 | exact; the disclosure is incomplete (B-2(c)) |
| 19 | "every D8 item is read again (A2.3's rule)" | ADR :1214–1217 | correct |
| 20 | "No R0447 or R0454 record measured the polled path's window extremes" | sweep: `rs_step_min` appears only in R0454's DMA captures 03–06 | correct project-wide; "could only be chosen from the DMA path's own data" does not follow (C-5) |
| 21 | 0.25 % is "the modulation D6 names as the oscillation ANNEX §A.3 warns of" | ADR :340–343 | correct |
| 22 | "(and Alternative (I) declines to accept)" | ADR :639–641: (I) "accepts a 0.25 % modulation … Rejected for D6" | literal reading inverted: m-1 |
| 23 | R-PO's spread 0.33 % | 215 / 65,536 = 0.328 % | correct |
| 24 | the disposition "1 Regola alla lettera" | bootB_final :67 | exact; the options offered are not recorded (m-5) |

## 3. Changing a criterion after a failed reading

**The form is legitimate.**
- A2.3's "no further exception" applied to the A2 re-read. Francesco
  applied it: Gate 4 not passed, the DMA path does not ship.
- A3 excuses nothing retroactively, and it is read at a new sitting on
  every D8 item. Returning to specification after a Gate 4 failure is the
  ordinary path (D8's dispositions, :533–535).
- The statement that the final session's end values "are not a reading of
  A3" is clear.

**The substance is not yet shown.** A reasonable owner would ask four
questions that A3 does not answer (B-2):
1. **Was the "defect" known when the clause was ratified?** Yes.
   - Attempt 3's N-5 (`gate2_review_attempt3.md:225-227`): "R0447's band,
     65,508–65,561, comes from end-of-run values. Its lower edge sits at
     the observed equilibrium".
   - Its repair (:246–252) was to prefill to `TARGET_FILL` and "make the
     band binding on the scale and on R-PO +pacing". The model behind the
     repair "stays at 65,509–65,522 from second 6" (:139, :235–236).
   - Revision 4 adopted it (D3 :219–222; D9 decision 3 :598–605), and it
     was ratified.
2. **Why did the reading fail, then?** Because the target diverged from the
   model, not because the statistics differ. That is what the record
   shows, and A3 does not say it (§4).
3. **Does the new criterion pass everything already seen?** Yes.
   - All six DMA-path end values (boots 3, 4, A, B).
   - All 25 end-of-run values in the repository, on both paths (C-2).
4. **Is this the same clause's second amendment after a failed reading?**
   Yes. A2 amended D8.5 after boots 3–4; A3 amends it after the final
   session.
   - The project's condition discipline forbids revisiting a criterion
     opportunistically.
   - A3 must say why this is not that.

**An outcome-independent argument exists, and A3 should make it.**
- **The argument.** The extremes of a per-field signal over at least 250
  fields (scale) or about 1,650 (R-PO) are compared against the spread of
  four single samples. For any controller whose observable carries
  per-field noise, that comparison is biased toward failure.
- **Why it is outcome-independent.**
  - The ratified model was noise-free on the scale and R-PO.
  - The ADR's own D8.5 already concedes the noise mechanism for Kickstart
    (:509–512).
  - Attempt 3 said "the same happens on today's ring-only path" (:241).
- **What it gives A3.** Stated with its history, this argument makes A3 a
  forward-only correction in A2.2(2)'s sense. The bare "two different
  statistics" does not, because the ratified record chose that comparison
  knowingly.

## 4. Technical soundness

**(a) The like-for-like premise holds.**
- R0447's four figures are the last controller value of each LISTEN run.
  R0447 had no window instrument.
- At steady state the mean step must equal the production-to-consumption
  ratio, or the queue drifts.
- With the tap at 55,420.234 pairs per Amiga second, paced 1:1 to the
  generic timer, and the PWM at 55,441.478 pairs/s, the settled step is
  65,510.89.
- **The measured references agree.** The polled path on today's stages
  reads 65,510 on the scale in six captures and 65,512 on R-PO in two. The
  DMA path reads 65,513–65,514 (scale) and 65,511–65,512 (R-PO).

**(b) The transfer holds only on a gap-free, hold-free delivery.**
- FIFO gaps and R1 holds lower the ring's consumption, and the equilibrium
  step rises. R0447's crackling configurations show it: 65,541, 65,548 and
  65,561.
- D8.2 binds gaps, holds and empties to zero, so on a passing run the
  premise holds. A3 must say that it depends on D8.2 (C-1).

**(c) The window excursions are not a settle.**
- The law is proportional: `err × 41 / 64`, once per field (branch
  `am_audio_rpi4.c:796-803`).
- The loop gain is ≈ 0.011 per field and τ ≈ 1.85 s, attempt 3's figures,
  reproduced. Approached from above, it cannot undershoot.
- On every binding reading, the from-5 s minimum is the whole-run minimum:
  `rs_step_min` = `rs_step_min5` = 65,456, 65,460 and 65,408.
- So the lowest step of each run came after 5 s, 50–103 units below the
  equilibrium.
- **These are disturbances or oscillation.** A3.4(c) calls them "a slow
  settle" and "drift" without evidence.
- **The candidates in the record:**
  - the sampling instant moving with compute time (D8.5 :509–512;
    attempt 3 :237–244);
  - the scale's per-second in-run prints. They are present in the final
    session (`05-…:86-95`) and absent from R0447's band runs;
  - R-PO's paced run starting over-full (A2 :1057–1061;
    `ring_dropped=194`, `06-…:146`).
- **A first check.** A rough estimate of the print effect does not settle
  the scale's −55 on its own. A 38-character line and the UART's 32-entry
  FIFO bound the core's stall to well under the 3.5 ms line time. So the
  mechanism is open, not identified.

**(d) What dropping the window's pass/fail loses.**
- The band clause is the instrumented guard for D6.
  - Revision 1's reading already bound "`rs_step` within its measured
    band" (`0dac52cd`:220).
  - Alternative (I) (:639–641) rejects "re-declar[ing] D8's `rs_step`
    band" because that would accept the 0.25 % modulation.
- After A3, a 0.25 % peak-to-peak periodic modulation around the
  equilibrium (164 units):
  - lands inside the band on the single end sample about 22 % of the time
    (a sinusoid) to 32 % (a sawtooth);
  - never reaches clause 2's ±1,311.
- **Only the ear would catch it,** and D8.1 has never been read on R-PO,
  the stage whose from-5 s spread (0.33 %) exceeds D6's figure (C-3).

**(e) The end sample is a weak statistic in both directions.**
- **Too permissive.** Every end-of-run value in the repository lies inside
  [65,508, 65,561]: 25 readings on both paths, R0446–R0459, including three
  from crackling configurations.
- **Fragile.** The floor lies 2.9 units under the equilibrium, and the
  polled path's clean readings sit on it (65,508 twice, 65,509 twice).
  Attempt 3 named this: "a pre-declared bar must not sit on its own
  equilibrium" (:233–234).
- Clause 1 is still worth keeping. It is an equilibrium check, and it
  catches a rate or configuration error. But A3 must state its power (C-2).

**(f) Delegating to D8.1 changes the disposition class.**
- Failing item 5 "sends the release back, and the DMA path does not ship".
- Failing item 1 "is a defect to find before any freeze" (:533–538).
- A3 moves the oscillation concern from the first class to the second
  without saying so (C-3).

**(g) The deferred window bound's register row is not concrete** (C-6).

## 5. Completeness and consistency

- **D8.5 on `main` (:505–512) still states three clauses as binding.**
  - "within ±2 %": replaced by A2.2(3).
  - "`ring_short` does not increase": retired by A2.2(2).
  - The window band: A3.
- **A2's in-place annotations are missing.** A2 says "each annotated in
  place at Gate 3" (:979), but on `main` only D3 carries one (:228). D8's
  window paragraph, PWM-flags paragraph, counter list and item 5 carry
  none. A3 inherits that gap (C-8).
- **Other passages premised on the replaced comparison:**
  - D3's prefill rationale (:219–222);
  - D9 decision 3's "under R0447's band at the check" (:601–602);
  - A2.2(3)'s band bullet (:1153–1154);
  - A2.5's G4T-A1–A3 row, whose trigger (the A2 re-read) has fired
    (:1270–1272).
- **Gate 3 scope** is clear except for the snapshot (C-4). **The re-read**
  is one sitting, which is right, but its composition is unstated (C-9).
- **Alternatives:**
  - (a)–(c) are honest in intent. (c)'s reasons rest on the unevidenced
    "slow settle" (§4(c)).
  - The alternative that removes the missing-reference problem, measuring
    the polled window in the same sitting, is absent (C-5).

## 6. Priority order (§7.3)

- **Historical Fidelity comes first.** The window excursions are
  excursions of the output's pitch from Paula's crystal-exact rate: 0.11 %
  and 0.33 % peak-to-peak on the binding stages. A3 removes the only
  binding measured bound on them.
- **Architectural Correctness comes second.** A like-for-like test is
  correct test design.
- **The order requires A3 to show that it does not buy a cleaner test with
  fidelity.** C-2 and C-3 are how. The ADR carries no psychoacoustic source
  for the audibility of such excursions, and this review asserts none. That
  is exactly why the by-ear reading must actually happen on every binding
  stage.

---

## 7. Findings

### BLOCKING

**B-1 — ANNEX §A.3 is misattributed (§6.4).**
- **Evidence.**
  - A3 :1345–1347: "**Audible oscillation**, which is what ANNEX §A.3 warns
    of, is judged by D8.1: clean by ear, Francesco. That is the ANNEX's own
    criterion".
  - ANNEX :117–120: "the control loop must be damped (an undamped
    fill-level follower oscillates audibly); every adjustment and every
    underrun is counted and reported (§6.1)".
  - The criterion is a property of the loop (damped), with audibility named
    as the harm of its absence, plus counting. §A.3 names no audibility
    test and no listener.
  - The claim carries weight: it is A3's ground for letting D8.1 stand in
    for the measured check it removes. Commit `d3978084`'s subject repeats
    it.
- **A reading considered and rejected.** The annex's preamble (:20–21) is
  perceptual. But A3 attributes the criterion to §A.3, whose specification
  note is "must be damped".
- **Classification.** Blocking regardless of weight, per the 2026-09-06
  ruling.
- **Remedy.** "ANNEX §A.3 requires a damped loop and names audible
  oscillation as the harm of an undamped one. D8.1 judges that harm by ear.
  After A3, damping below the clamp rests on the loop's design (D6's
  first-order proportional law), with no measured pass/fail check (see
  C-2)."

**B-2 — The justification omits the record that decides whether A3 is a
correction or a reshape.**
- **Evidence.** §3 and §4(c):
  - (a) the comparison was flagged by attempt 3's N-5 and kept on a model
    predicting 65,509–65,522 from second 6;
  - (b) the target diverged, with the whole-run minimum after 5 s and 50–103
    units below the equilibrium under an approach from above, unexplained,
    while A3 calls it "a slow settle" and "drift";
  - (c) the disclosure omits boots 3–4's end values: 65,514
    (`03-…:97`), 65,513 and 65,511 (`04-…:97,146`). All six DMA end
    values, and all 25 in the repository, lie inside the band;
  - (d) this is D8.5's second amendment after a failed reading.
- **Remedy.** In A3.1 and A3.3:
  1. Cite N-5 and revision 4's response.
  2. State the divergence from the model, with the whole-run-minimum fact.
  3. Name the candidate mechanisms as hypotheses (§4(c)). Commit to one
     of:
     - a host reproduction on the attempt-2/3 queue model, with the
       scale's per-second prints and a variable compute time;
     - at minimum, C-2's discriminator at the re-read.
  4. Restate the defect as the outcome-independent noise argument (§3).
  5. Complete the seen-data disclosure.
  6. Say why a second amendment is not an opportunistic revisit.

### CONDITIONS

**C-1 — The band's composition and the transfer's premise.**
- **What the four values are.**
  - 65,508 twice: the clean runs, A (no flip) and F (the shipped flip with
    the drain in the mailbox wait).
  - 65,561 and 65,541: the B control runs, which Francesco heard crackle
    (`06-…:2-5`, `07-…:2-5`; `07-…:12`, 7 FIFO empties and a 1,846 µs gap).
  - They sit high because gaps cut consumption. R0447 boot 6, crackling,
    read 65,548 (`05-R0447…:3-4,12`).
  - "Its measured reference" (:1338–1339) is therefore true of the clean
    half only.
- **The references A3 does not cite.** The polled path on today's stages
  reads 65,510 on the scale:
  - R0449 `01-…:122`, `02-…:94` and `03-R0456diag…:94`;
  - R0456 `01-…:94` and `02-…:94`;
  - R0459 `01-…:94`.

  It reads 65,512 on R-PO (R0449 `02-…:136`, R0456 `02-…:136`). This is a
  Family A completeness gap.
- **Configuration differences.** R0447's band runs had no in-run prints.
  Today's scale has ten.
- **Remedy.**
  - State all of this.
  - State that A3.2(1) depends on D8.2 (gap-free, hold-free).
  - Use the band as ratified. It is not reopened.
  - Write "four runs in two boots", not "across boots" (:1303–1304).

**C-2 — State clause 1's power, and give the window a discriminator.**
- **Evidence.** §4(d)–(e):
  - the floor sits 2.9 units under the equilibrium;
  - all 25 recorded end values lie inside the band, crackling ones
    included;
  - a 0.25 % modulation passes a single end sample 22–32 % of the time.
- **Remedy: one of two.**
  - **(a) Recommended; it costs no extra session.** Add report-only
    per-field instruments, read at the re-read:
    - the count of fields from 5 s whose step lies outside the band;
    - the largest field-to-field |Δ`rs_step`|. A segment sawtooth moves
      the step by roughly 100 units or more per field, a settle by a few;
    - the field index of `rs_step_min5`, which tests the print hypothesis.

    Pre-declare their reading as feeding the register row's trigger.
  - **(b)** Record in A3.2 that after A3 no instrumented check bears on
    sub-clamp modulation, as a decision for Francesco.
- **Either way,** A3.2 states the floor margin, and that a failure by a
  few units at the re-read is a failure.

**C-3 — D8.1 has never been read on R-PO, and its disposition differs.**
- **Evidence.**
  - On R-PO:
    - boot 4's D8.1 row quotes boot 3's Kickstart words
      (`gate4_target_boot4.md:24`);
    - boot B's record has no D8.1 row;
    - the final run sheet asks for no listening on boot B
      (`session_run_sheet_final.md:41-49`).
  - On Kickstart, Paula is silent (`gate4_target_boot3.md:61`).
  - D8's dispositions, item 5 against item 1: §4(f).
- **Remedy.**
  - A3.2 states the change of disposition class.
  - A3.5 requires the run sheet to name a listening item on R-PO's paced
    run: the busy guest's tone during the ≈ 38 s paced run, after the
    unpaced capacity run. The listener judges pitch wobble as well as
    clicks.
  - Optionally, name R0459's music stage, now on `main`, tonal, 30 s, as a
    report-only listening object on the same image.

**C-4 — `rs_step_end` must come from the run-end snapshot.**
- **Evidence.**
  - D8 requires every counter to be snapshotted before any print
    (:457–462). `print_d8_line` reads `g_audio.d8` (branch `main.c:477-479`).
  - On Kickstart the stage runs on after t = 60 s (:1072–1073), and the
    controller keeps updating (branch `am_audio_rpi4.c:777-822`).
  - A3.5 lists `main.c` only, and "no delivery code changes".
- **Remedy.** In A3.5:
  - capture `rs_step_end` in `am_audio_rpi4_window_snapshot` (branch
    :640) and the `d8` struct. That is an instrument change in
    `am_audio_rpi4.c/.h`, not delivery;
  - print it from the snapshot;
  - add a host check that post-run controller calls leave it unchanged;
  - make the bounds inclusive (65,508 ≤ `rs_step_end` ≤ 65,561);
  - rule that a missing snapshot on a binding stage fails.

**C-5 — The alternative that removes the missing reference.**
- **Evidence.**
  - A3.3 says a window band "could only be chosen from the DMA path's own
    data" (:1363–1365).
  - With a zero mask, `main.c` already runs the polled path with the same
    instruments (branch :1106–1113, "audio stays polled").
  - A build of the same tree forcing mask 0 would therefore print
    `path=polled` with the from-5 s pair: the like-for-like window
    reference, from the same tree, stage and sitting.
- **Remedy.**
  - Add it as alternative (d), with its cost: a third image in the same
    sitting.
  - Dispose of it.
  - If it is taken report-only, it also discharges the register row.
  - Replace "could only" with "no record has measured".

**C-6 — The register row is not concrete.**
- **Evidence.**
  - Trigger 1, "an oscillation heard by ear", is already a D8.1 failure.
  - Trigger 2, "a later release that measures …", names no release or
    event.
  - The row carries no magnitudes.
  - It is absent from HISTORICAL_BOOT_MILESTONE_STATE.md.
- **Remedy.**
  - Record the magnitudes: scale 65,456–65,529; R-PO 65,408–65,623;
    Kickstart 65,043–65,522, reported only.
  - Anchor the trigger to named events: the re-read's C-2 reading, C-5's
    polled reference, and the next Platform Output audio release (C-AD1's
    owner, :556–558).
  - Write the row in the live register.

**C-7 — The A2.2(2) precedent does not match "on the same terms".**
- **Evidence.** A2.2(2) retired an "unattainable" (:1045–1046),
  "structurally unmeetable" (:1143) criterion. The window clause was
  meetable in the ratified model (attempt 3 :139).
- **Remedy.** Either establish structural unmeetability through B-2's noise
  argument, or write "on similar terms" and state the difference.

**C-8 — Stale text and the annotations owed** (§5).
- **Remedy.**
  - A3's "Amends" lists these passages:
    - D8.5 (:505–508);
    - the counter list (:485, `rs_step_end`);
    - A2.2(3)'s band bullet (:1153–1154);
    - D3 (:219–222) and D9 decision 3 (:601–602);
    - A2.5's G4T-A1–A3 row (:1270–1272);
    - the live register's R0454 row.
  - A3.5's Gate 3 applies A2's owed D8 annotations with A3's, so that D8.5
    no longer reads as three binding clauses that are gone.

**C-9 — The re-read's composition.**
- **Evidence.**
  - R0449, R0456, R0458 and R0459 are merged on `main`.
  - A3.5 does not state the images' tree, as A2.3 did (:1169–1175).
  - Two readings depend on the image: D8.6's validity, and the
    unattributed ≈ 3 % slowdown's row, whose trigger is `none` ≤ 134 or
    `+lut+audio` < 125 (bootB_final :29–53).
- **Remedy.**
  - State the tree: `main` at the build, plus R0454 with A1, A2 and A3.
  - Commit the integration diff, as A2.3 required.

### MINOR

- **m-1.** "(and Alternative (I) declines to accept)" (:1381–1382), read
  literally, says (I) declines what (I) accepts (:639–641).
  - The ADR does carry the intended claim: it rejected (I). So this is not
    classed under §6.4.
  - Reword it: "(the modulation Alternative (I) would have accepted, which
    the ADR rejected for D6)".
- **m-2.** "Before the crystal's tolerance" (:1337).
  - The pacer uses the generic timer (branch `main.c:579,589`). The PWM
    uses the oscillator (`SRC_OSC`, branch `am_audio_rpi4.c:364`).
  - If both come from one crystal, the tolerance cancels in the ratio.
  - Source the relation, or write "any rate difference between the pacer's
    time base and the PWM clock".
- **m-3.** Cite the tap rate to ADR-0046 D2 (the 64-CCK tap, :80–94,
  :146). `AM_AUDIO_RPI4_TAP_HZ_X100` is defined and never used.
- **m-4.** Give the §28.3 reason in A2's words (:975–976).
- **m-5.** "1 Regola alla lettera" selects option 1 of an unrecorded list
  (`7b8c569c`). Record the options verbatim in `gate4_target_bootB_final.md`.
- **m-6.** `gate4_target_bootB_final.md:57-59`, "Every D8 item passes …
  except D8.5's band clause", overstates: D8.1 was not read on R-PO, and
  D8.7 was not read on boot B. Correct the record; this is outside A3's
  text.
- **m-7.** "Exactly where R0447's did" (:1308) should read "inside R0447's
  end-of-run band". The clean R0447 runs settled at 65,508.
- **m-8.** A3.4(b) rejects a derived window band as modelled, while
  A3.2(1) rests on a derived nominal. State the difference: two exact
  constants, against a modelled compute-time distribution.
- **m-9.** "The DMA path is not needed for the milestone's objective"
  (:1399–1400). Cite the state file (:12) and the R0458 annotation
  (:86–92).
- **m-10.** "Becomes two clauses": clause 2 is A2.2(3)'s clamp, unchanged.
  Say so.
- **m-11.** State Gate 3's model, per rules 13–14, as the base ADR's status
  does (:10).

---

## 8. What this sends backward

- **Gate 0 scope:** unchanged. A3 stays inside R0454's objective.
- **Gate 1:** A3 returns for a revision that applies B-1, B-2 and C-1 to
  C-9.
- **Gate 3's scope grows by:**
  - the snapshot field and its host check (C-4);
  - the owed A2 annotations (C-8);
  - C-2(a)'s report-only counters, if chosen;
  - C-5's forced-polled build, if chosen.
- **The re-read's run sheet grows by:**
  - a named R-PO listening item (C-3);
  - the image composition (C-9);
  - C-5's third image, if chosen.

  It stays one sitting, and its cost is stated.

## 9. Verdict

**FAIL: B-1 (§6.4) and B-2 (the integrity of changing a criterion after a
failed reading).**
- **The decision's core is endorsed in principle:**
  - the end-of-run step against R0447's end-of-run band;
  - the from-5 s clamp retained;
  - the extremes reported.
- **The next attempt** can be a mechanical verification pass once B-1, B-2
  and C-1 to C-9 are applied. This is a recommendation for Francesco's
  decision, not a gate-pass.
