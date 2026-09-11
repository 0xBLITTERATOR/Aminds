# ADR-0056 (R0454) — Gate 2 attempt 3: the mechanical verification pass

- **Reviewer model:** Opus 5 (`claude-opus-5`), the `gate-architecture-review`
  subagent on its frontmatter default, under rule 13 (Gate 0's escalation of
  Gates 2–3).
  - The Machine Timing override does not apply. This is not a fallback, so
    there is **no rule-14 substitution**.
  - Settings as read: the repository `.claude/settings.json` has no model
    key; `~/.claude/settings.json` has `"model": "claude-fable-5-1[1m]"` and
    no `effortLevel`. The effort level is therefore not confirmable. That is
    an observation, not a finding.
- **Date:** 2026-09-11.
- **Object:** `docs/adr/0056-audio-dma-delivery.md`, **revision 3**, on
  `main` at `ae54a9ba`. The commit also carries:
  - the release document;
  - `docs/research_gate0.md`;
  - `docs/sources/README.md`;
  - `HISTORICAL_BOOT_MILESTONE_STATE.md` (§1, rows 235 and 314).
- **Mode:** the mechanical verification pass that attempt 2 recommended
  (R0440's precedent). The same reviewer as attempt 2; not blind by design.
  - I checked every attempt-2 finding against the files.
  - I opened every passage revision 3 newly cites.
  - I re-ran the attempt-2 models against revision 3's rules.
  - No commit, no branch switch. Scratch lived under
    `…/scratchpad/r0454_g2c/` and has been removed.
- **Authority:** a recommendation to Francesco. Ratification is his.

---

## VERDICT: **PASS WITH CONDITIONS** — 0 blocking, 6 conditions (N-1…N-6), 7 minors

**What revision 3 gets right.**
- It disposes **every** attempt-2 finding (B-1 a–b, C-1…C-9, m-1…m-15;
  table in §2). The dispositions are correct.
- Every newly cited passage carries its claim (§1).
- The protocol model, re-run, still shows:
  - no skip, repeat or reorder;
  - R1 always held;
  - no reachable rewrite (450 runs, N ∈ {2, 3, 8});
  - revision 3's 0.58 ms bound confirmed: exactly 2 × 16 pairs at most,
    counted from the link's DRAM visibility.
- The prefill does what C-1 asked. The queue model gives **f ≥ 6 from the
  first link (≈ 33–35 ms) in every second of a 12 s run, and no hold**.

**What the re-run found.** The new conditions all sit in the new
fallback, self-test and reading rules, not in D1–D5:
1. The stall watchdog's two rules can fire on a healthy engine. The
   fallback is sticky, so one false trip turns the rest of the boot polled
   and fails the reading (N-1, N-2).
2. The reading has no window *end*, so the chain's play-out into the tail
   hold after each run can be counted (N-3).
3. D8.6's validity paragraph contradicts itself (N-4).
4. D8.5's `rs_step` band is likely to fail by construction, both with the
   prefill as set and on the Kickstart stage (N-5).
5. Where the two self-test stages run is not stated, and the re-init order
   lists one that cannot run in init (N-6).

**These conditions do not need another review.** Each is a wording or
threshold change to D7/D8. Apply them to the ADR text before ratification.
The session checks them against this document. No further review needed.

---

## 1. Newly cited passages, opened

| Claim (ADR line) | Source opened | Carries it? |
|---|---|---|
| Lite TI: `TDMODE`, `DEST_IGNORE`, `SRC_IGNORE`, `NO_WIDE_BURSTS` reserved, "bits 31:26, 11, 7 and 2:1" (145-147) | Table 47 (R0440 extract, Lite TI): "31:26 Reserved", "11 Reserved", "7 Reserved", "2:1 Reserved" | **yes** |
| Table 48 `XLENGTH` "Updated by the DMA engine as the transfer progresses" (99-100) | Table 48: "15:0 XLENGTH … Updated by the DMA engine as the transfer progresses." | **yes** |
| Table 49 bit 28 `LITE`, bits 7:4 `OUTSTANDING_WRITES` "the number of write responses that have not yet been received" (104-107, 348) | Table 49: "28 LITE … Set if the DMA is a reduced performance LITE engine. RO 0x1"; "7:4 OUTSTANDING_WRITES … Returns the number of write responses that have not yet been received" | **yes** |
| §4.5, **p. 63** (101) | TOC "4.5. DMA LITE Engines … 63"; stored page footer "4.3. AXI Bursts 63" | **yes** (B-1(b) repaired) |
| §8.6 RPTL: "sharing channels must have their RPTL i bit set to zero", and RPTL = 0 is "Transmission interrupts when FIFO is empty" (574-577) | `sources/bcm2711_ch8_pwm_pp127-132.txt:12` (FIF1) and `:8` (Table 153) | **yes** |
| `AM_AUDIO_RPI4_TARGET_FILL` = 2,048 on the ring; ADR-0052 D3 "declares no target value" (33-37) | `am_audio_rpi4.h:69` (`RING_CAP / 2`); ADR-0052:113, 120-121 (the target left to the D4(d) VERIFY); no 2,048 anywhere in ADR-0052 | **yes** (B-1(a) repaired) |
| Francesco's capacity-only bar (444-445) | ADR-0052 A1.3 (`:390-397`) and A1.7(1) (`:553-556`): "Fissiamo la soglia a 1.15x … The same reading of D5 applies to R0454's ADR-0056 D8.6" | **yes** (pointer missing: n-4) |
| (L): "R0449's session heard it in Kickstart's Copper phase" (577-578) | `releases/R0449_Kickstart_Cold_Start/docs/gate4_target_boot3.md:60-81`: sounds "after the scale and before the Kickstart screen", read against boot 1's counters | **yes, uncited** (n-3) |
| G3-F1 pairing marked as inference (68-73) | `01-R0449…log:130-131` | **yes** |

## 2. Attempt-2 disposition

| Attempt 2 | Revision 3 (file:line) | Status |
|---|---|---|
| **B-1(a)** "ADR-0052 D3's 2,048" | ADR:33-37 (the code constant cited; "declares, for the first time in an ADR"); ADR:318 | **DISPOSED** |
| **B-1(b)** §4.5 p. 64 | ADR:101 p. 63; README row corrected | **DISPOSED** (README typography: n-6) |
| **C-1** start-up ramp, counter windows | Prefill ADR:195-204; windows ADR:396-400; host case :612; C-AD1 :482; decision 3 :528-531 | **DISPOSED.** Model: f ≥ 6 from the first link. **Window end missing → N-3.** |
| **C-2** re-fetch premise untested | Two-stage self-test :333-343; watchdog :367-373; D8.9 :459-460; residual :490-492; D4 :267-270 | **DISPOSED in intent.** **The watchdog thresholds → N-1, N-2; the self-test sites → N-6.** |
| **C-3** deadband premise; read protocol | :295-308; the DEADBAND prose correction in Gate 3's scope :301-303, :599 | **DISPOSED** |
| **C-4** late links uncounted; 0.58 ms | `dma_late_links` :407-410; `min_fresh` pre-append :411-412; items 2 and 4 on all stages :433-439; bound :253-256, :264-266; decision 2 :526-527; narrative :245-252 | **DISPOSED** (model: ≤ 2L from visibility) |
| **C-5** detection site, print site, stop order, disclosure | Every call :364-373; the driver never prints :135-138; boot check both files :469-472; sequence :345-357; cost and sticky :359-362 | **DISPOSED** (a narrow race remains: n-2) |
| **C-6(a)** baseline comparability | Capacity-only bar (Francesco); `none` ≥ 136, identical workload, ±1 explained :444-454 | **DISPOSED**, but **the paragraph is self-contradictory → N-4** |
| **C-6(b)** threshold semantics; R-AD3 | `fifo_full_seen` :414-417; D1 :158 now true; R-AD3 owner R0454, Gate 4 :493-496 | **DISPOSED** (R-AD3 has no procedure in D8: n-1) |
| **C-6(c)** item 5 instruments | `rs_step_min/max`; `ring_short` "does not increase" :440-443 | **DISPOSED**, but **the band test fails by construction → N-5** |
| **C-6(d)** GAPO2, RERR1 | :426-428, :435 | **DISPOSED** |
| **C-6(e)** dispositions | :462-467 | **DISPOSED** |
| **C-7** pairing inference | Context :68-73; D3 :211-212; row 235 | **DISPOSED** |
| **C-8(a)** R0456 overlap | Release document integration annotation; Consequences :585-588; D7 :378-379 (A1.1's hook becomes the producer) | **DISPOSED** |
| **C-8(b)** §28.3 | Release document Scope IN annotation; Amends 3 :38-41; decision 1 | **DISPOSED** |
| **C-8(c)** stale state file | `HISTORICAL_BOOT_MILESTONE_STATE.md` §1 (:67-68) and row 314 | **DISPOSED** |
| **C-9** residual owners/triggers | D9 :489-520 (every item has an owner and a named trigger) | **DISPOSED** (no rows exist yet: n-5) |
| **m-1** blast radius | D9 :516-520; Consequences :597-598 | **DISPOSED** |
| **m-2** B-ii, F-AD9 | `research_gate0.md:496, :659` annotated | **DISPOSED** |
| **m-3** §1.3 barriers | :168-171 | **DISPOSED** |
| **m-4** Lite reserved bits, Table 48 | :145-147, :99-100 | **DISPOSED** |
| **m-5** alternative (L) | :574-578 | **DISPOSED** (uncited clause: n-3) |
| **m-6** cost inconsistency | :379-381, :582-584 | **DISPOSED** |
| **m-7** query once; sticky fallback | :125-129, :360-362 | **DISPOSED** |
| **m-8** FIFO latency "at most" | :318-320 | **DISPOSED** |
| **m-9** host memory model and cases | :612-619 | **DISPOSED** |
| **m-10** latency-annex row, A/V offset | D9 :511-515; D6 :320-323 (marked ESTIMATE) | **DISPOSED** (pointer: n-7) |
| **m-11** release doc revision-1 list | "SUPERSEDED" annotation | **DISPOSED** |
| **m-12** README | Blank line removed; pages corrected | **DISPOSED** (n-6) |
| **m-13** first append from `H_init`; initial state | :225-226, :240-241 | **DISPOSED** |
| **m-14** unknown `CONBLK_AD` | :228-230, :345-346 | **DISPOSED** |
| **m-15** stale controller prose | :301-303, :599 | **DISPOSED** |

## 3. Models re-run against revision 3 (scratch, removed)

**Protocol model** (attempt 2 §6.3(1), unchanged rules).
- **Setup:** 450 runs, N ∈ {2, 3, 8}, S = 4, L = 16. The clean of the link
  may now lag its store by up to six producer operations.
- **Invariants:** 0 violations of order, R1 or reachability.
- **Dwell of the engine in a hold whose link is already made:**
  - at most **32 pairs = exactly two laps from the link's DRAM
    visibility**;
  - **43 pairs from the link's CPU store**, the extra being the clean's
    latency.

  This bears on N-1.

**Queue model** (attempt 2 §6.3(2)), revised in two ways:
- the controller is sampled where the code samples it, at the end of the
  field's compute (`gov_present_and_track` runs before the throttle wait,
  `main.c:500-505`);
- revision 3's prefill applies (the first link once the ring holds
  `TARGET_FILL` − 256).

| Case | First link | min fresh, each second 0–13 | `rs_step` range |
|---|---|---|---|
| scale-like, c = 1.29, prefill T − 256 | ≈ 33 ms | 6 throughout, no hold | 65,505–65,508 in second 6; 65,508+ only from ≈ 7–8 s |
| scale-like, prefill **T** | — | 6 throughout | 65,509–65,522 from second 6 on (approach from above) |
| Kickstart-like, fields at 1.7× in 2–7 s, prefill T − 256 | — | 6 throughout | **65,569–65,609** in 2–3 s; **65,384–65,436** in 7–8 s; 65,505 at 13 s |

**Method notes.**
- The equilibrium in the model is 65,510 (55,420.23 / 55,441.5).
- R0447's end-of-run band is 65,508–65,561. The boards read 65,510–65,512
  on R0449 boots 1–2.
- The Kickstart row *assumes* uniformly faster fields for 5 s. The
  mechanism, a sampling instant that moves with compute time, is certain.
  The magnitude is not.

## 4. New findings

### Conditions

**N-1 — Watchdog rule 1 has no margin, and its start instant is unstated** (ADR:368-369).
- **The rule:** "the engine seen in a hold whose in-memory link is not
  self for more than two laps".
- **D4's own bound (:253-255):** remainder plus one lap, ≤ 2 laps, counted
  from DRAM *visibility*. The model reaches exactly 2 laps.
- **Where it breaks:**
  - counted from the link's store, which is when the in-memory link stops
    being self, the dwell adds the clean's latency and can exceed 2 laps;
  - producer-call sampling adds jitter either way.
- **Consequence:** a false trip. The fallback is sticky (:360), so the
  rest of the boot runs polled and item 2 (`dma_stalls` = 0) fails.
- **Repair:** use **three laps (0.87 ms)**, the self-test's own figure
  (:340-341), counted **from the completion of step 2's `dsb sy`**.

**N-2 — Watchdog rule 2 can fire in a legitimate self-linked hold** (ADR:370-371).
- **The rule:** "`CONBLK_AD` and `TXFR_LEN` unchanged across calls spanning
  more than 2 ms".
- **Where a self-linked hold occurs:**
  - `H_init` during the prefill;
  - the tail hold after each run's audio plays out.
- **Why two samples can match.** In such a hold `CONBLK_AD` is constant
  by design, and `TXFR_LEN` cycles through 32 values per lap. So two
  samples more than 2 ms apart match with probability ≈ 1/32.
- **Where > 2 ms call gaps can occur, with no hook call inside.** None of
  these durations is measured:
  - R0456's whole-allocation clear in `am_fb_rpi4_init`: 2.3 MB zeroed and
    cleaned, with a hook call only every 1,024 lines against 626 lines
    allocated (ADR-0052 A1.2);
  - the Kickstart stage's ROM load and checksum;
  - any stage setup between audio init and the model's first step, which
    falls inside the prefill.

  Each such gap risks a few-percent false stall. With the sticky fallback,
  that is a spurious FAIL of the session. The rule must be safe whatever
  the gap.
- **Repair:**
  - apply rule 2 **only while `CONBLK_AD` maps to a segment CB**. There
    `TXFR_LEN` falls monotonically, so equality across ≥ 2 ms is a real
    stall;
  - a stall inside a self-linked hold is harmless, since the output is
    already R1's hold. Rule 1 catches it as soon as an append links the
    hold. No coverage is lost.

**N-3 — The counter windows have a start but no end** (ADR:396-400).
- **What happens after a run.** When a paced run ends, production stops
  and the chain plays out in ≈ 42 ms into the tail hold.
- **Why it matters.** The printing that follows runs the producer through
  the UART hook: ~310 characters ≈ 27 ms before `final_fill` today (row
  245), and more after. That can count a hold episode and drive
  `min_fresh_segments` to 0 before the counters are printed. Items 2 and 4
  would then fail by construction.
- **Repair:** every counter is snapshotted at the run's end, before any
  print, as `final_fill` already is (:423-424). The window is [prime, run
  end].

**N-4 — D8.6's validity paragraph contradicts itself** (ADR:446-452).
- **The contradiction.** It says "Valid only if … **`none` ≥ 136** …", and
  then "If `none` < 136, the comparison with R0449 boot 2 … is void … and
  the absolute capacity ≥ 115 still binds".
- **What follows from the capacity-only bar.** It is absolute, so it needs
  no `none` floor to be fair. The floor conditions only the informational
  `+lut+audio` comparison with boot 2.
- **Repair:**
  - binding validity: `none` flat within ±1, `throttled` = 0x0, identical
    workload;
  - the `none` ≥ 136 floor governs only the informational comparison;
  - delete "The bar is then read against the same image's own `none`",
    which has no meaning for an absolute bar;
  - cite ADR-0052 A1.7(1) for the bar (n-4).

**N-5 — D8.5's `rs_step` band is likely to fail by construction** (ADR:440-443).
- **The band.** R0447's band, 65,508–65,561, comes from end-of-run values.
  Its lower edge sits at the observed equilibrium (LISTEN F read 65,508;
  R0449 boots 1–2 read 65,510–65,512).
- **(a) The prefill starts from below.** Prefilling to `TARGET_FILL` − 256
  starts the queue about 216 samples below equilibrium. The proportional
  law approaches from below with τ ≈ 1.85 s (≈ 92 fields), so `rs_step`
  is still 3–5 units under 65,508 at "5 s after the prime" (the model's
  second 6: 65,505–65,508).
  - This is a margin of a few units, but a pre-declared bar must not sit
    on its own equilibrium.
  - **Prefilling to `TARGET_FILL` itself** makes the approach come from
    above. The model then stays at 65,509–65,522 from second 6.
- **(b) Kickstart's Copper phase moves the sampling instant.** The
  controller samples at compute end. During that phase the per-field
  compute time changes, and the sampled queue moves with it although the
  real queue does not.
  - The same happens on today's ring-only path.
  - The model gives excursions of roughly +0.1 % during the phase and
    −0.2 % after it, recovering over several seconds.
  - The magnitude rests on an assumed field speed. The direction is
    certain.
- **Repair:**
  - prefill to `TARGET_FILL` (seven segments still fill at once, with
    ≈ 512 samples left in the ring). Also fix the wording, n-6;
  - make the band binding on the scale and on R-PO +pacing;
  - on Kickstart, report the band only, or bind it from a stated time well
    after the Copper phase (e.g. from t = 25 s after reset; the phase ends
    ≈ 7 s after reset, and the model needs > 6 s to settle).

**N-6 — Where the two self-test stages run is unstated, and the re-init order cannot hold as written** (ADR:333-343, 383-390).
- **The order as written.** Re-init lists "5. the prefill; 6. the
  self-test".
- **Why it cannot hold:**
  - the prefill completes only once the model has produced about 37 ms of
    audio, so it cannot finish inside init;
  - the re-fetch stage needs the first link, which comes after the
    prefill;
  - "the producer must observe … within 5 ms" leaves open whether it is a
    bounded busy-wait or a check spread across calls. Only a busy-wait has
    a well-defined deadline.
- **Repair:**
  - **pacing:** a bounded busy-wait inside `am_audio_rpi4_init` after
    arming (≤ 5 ms; `H_init` is looping);
  - **re-fetch:** a bounded busy-wait (≤ 0.87 ms) inside the producer call
    that makes the first link after the prefill, once per stage. This is a
    HAL-owned wait. It records its result for `main.c` to print (D8.9);
  - re-init step 5 becomes "enter prefill (the first link waits for the
    ring threshold)".

### Minors

- **n-1 R-AD3 has no procedure.** Its VERIFY is assigned to R0454's Gate 4
  (:493-496), but neither D8's reading nor the Code list gives a
  procedure. Add one line: at a stage end, with the FIFO full (`FULL1`),
  set `ENAB` = 0 and time until `EMPT1` sets; expect ≈ 577 µs for 64
  words.
- **n-2 A narrow race in the fallback sequence** (:347-350). After
  `ENAB` = 0, a write already granted by a DREQ sampled before the change
  can still issue after `OUTSTANDING_WRITES` reads 0.
  - Wait for `CS.DREQ_STOPS_DMA` = 1 ("paused … due to the DREQ being
    inactive", Table 38) **and** `OUTSTANDING_WRITES` = 0.
  - Put a `pwm_delay` between `CS.RESET` and `CLRF`.
- **n-3 An uncited clause.** (L)'s "R0449's session heard it" (:577-578)
  should cite `releases/R0449_Kickstart_Cold_Start/docs/gate4_target_boot3.md:60-81`.
  The attribution of Francesco's report to FIFO starvation rests on timing
  ("after the scale and before the Kickstart screen") and on boot 1's
  counters. Say so.
- **n-4 A missing pointer.** D8.6's "the one Francesco fixed on 2026-09-11
  for R0456" should cite ADR-0052 A1.3/A1.7(1), which names ADR-0056 D8.6
  explicitly.
- **n-5 No register rows yet.** D9 says the re-fetch premise's "row stays
  in the register" (:491), but no such row exists
  (`HISTORICAL_BOOT_MILESTONE_STATE.md` has none for R0454's new
  residuals). Write the rows now (the live-register rule), or say "rows
  written at Gate 5" and list them.
- **n-6 Wording and typography.**
  - The prefill's "enough to fill six segments at once" (:196-197): 2,048
    samples fill all seven free segments (1,792) with ≈ 256 left, and six
    lie ahead once the first plays. Superseded if N-5's `TARGET_FILL`
    prefill is taken.
  - README row: unbalanced parentheses; §4.4 unnamed.
- **n-7 The A/V estimate needs its sources** (:320-323). Its "presented
  about one field after it is drawn" should cite ADR-0052 D2 (flip at the
  field boundary) and the latency annex's "Tight double: +0–20 ms"
  (`ANNEX_Latency_Budget_Platform_Output.md:62`). It is already marked
  ESTIMATE.

## 5. Francesco's decisions

1. **Ratification of ADR-0056** with D9's five decisions:
   - the ADR-0052 D3 amendment under §28.3;
   - the ≤ 0.58 ms recovery cost;
   - the prefill;
   - C-AD1;
   - R-AD3.
2. **The prefill level (N-5).** Prefill to `TARGET_FILL` (2,304, ≈ 42 ms of
   start-up hold; recommended) rather than `TARGET_FILL` − 256 (≈ 37 ms).
   Either way the protection is f ≥ 6 from the first link.
3. **Kickstart's `rs_step` reading (N-5(b)):** report only, or bind from a
   stated time after the Copper phase.

## 6. Recommendation

**Gate 2: PASS WITH CONDITIONS, recommended to Francesco.**
- Apply N-1…N-6 and the minors to the ADR text before ratification. The
  session checks them against §4; no further review is needed.
- Then ratify. Gate 3 runs on Opus (rule 13).
- The re-fetch premise remains the one target VERIFY that only the Gate 4
  session can discharge (D8.9).
