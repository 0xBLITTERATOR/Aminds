# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A3, attempt 3 (blind)

**Model and effort, as configured (§7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default. This is not the Machine Timing design phase (closed 2026-08-24), so
no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json`: a `permissions` block only, with
  no `model` and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  a `permissions` block and `agentPushNotifEnabled`; no `effortLevel` key.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope.** "Amendment A3 (R0454, PROPOSED 2026-09-11, revision 3)",
`docs/adr/0056-audio-dma-delivery.md:1284-1871`, and its status line (`:3`).
Reviewed at `9a27bc21`; `HEAD` moved to `3f64ca39` during the review, which
differs only in the live register's R0454 row (`HISTORICAL_BOOT_MILESTONE_STATE.md:359`).
The ADR text is identical at both. The base ADR (revision 4), A1 and A2 are
context.

**Blindness.** No author reasoning beyond the repository. Attempts 1 and 2
(`gate2_review_a3_attempt1.md`, `gate2_review_a3_attempt2.md`) were read as
the record this attempt must dispose of.

**Evidence read.**
- ADR-0056 in full; `ANNEX_Reactivity_Mechanisms.md` §A.3; ADR-0046 D5's
  completion note; ADR-0040's field-length block.
- `gate2_review_attempt3.md` (N-5, the queue model), `gate2_review_a3_attempt1.md`,
  `gate2_review_a3_attempt2.md` (§4, §6, Appendix A).
- `gate4_target_bootA_final.md`, `gate4_target_bootB_final.md`, and the raw
  captures 03–06 of R0454; R0447's captures 05–07; the polled captures of
  R0446, R0449, R0456, R0459.
- On `release/r0454-audio-dma-delivery` (`cfc7e36e`, worktree): `am_audio_rpi4.c/.h`,
  `am_pwm_dma_rpi4.c/.h`, `main.c`, `guest.c`, `CMakeLists.txt`,
  `src/hal/rpi4/CMakeLists.txt`, `tools/check_rpi4_boot_image.sh`,
  `test_pwm_dma_chain.c`, `gate3_addendum_a2.md`.
- On `main`: `main.c` (the R0459 music stage), `guest.c`, `src/machine/am_timing.c`,
  `include/aminds/am_timing.h`, `src/machine/am_bus.c`, `tests/execution/busy.c`.
- `HISTORICAL_BOOT_MILESTONE_STATE.md` (`:12`, `:262`, `:280`, `:359`);
  `research/Target_Speed_Variance/plan.md`.

**Executed.**
- Every file:line, quotation, figure and count revision 3 cites, opened (§3).
- The model's own field length re-derived from `am_timing.c`/`am_timing.h` and
  cross-checked against three target captures (§4.2).
- `q_dl`'s algebra re-derived from `gov_deadline`, `am_bus.c`'s tap,
  `am_audio_rpi4_queue_fill`, `am_pwm_dma_queued_pairs` and
  `am_audio_rpi4_elastic_field` (§4.1).
- Sweeps: every `rs_step=` in every target log (25 values, 21 inside
  65,508–65,514); every `71,051`/`70,824` in the repository; every host build
  of `am_audio_rpi4.c` (still none).
- Arithmetic in Appendix A, so it can be rebuilt. It is model-grade, not
  evidence about silicon.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**PASS WITH CONDITIONS.** No blocking finding. Attempt 2's B-1 and C-1 to C-9
are disposed of, and both deliberate departures are sound. The decision —
clause 1 like with like, the clamp kept, the window reported with a
lead-corrected instrument, a heard wobble in item 5's class — is endorsed.

**The conditions are two substantive and four smaller ones.**

- **C-1 (the field length).** Revision 3's new sawtooth signature is derived
  from "a field lasts 71,051 CCK" (`:1758-1759`). 71,051 is the PAL **long**
  field (313 × 227). The model's non-interlaced field is the **short** one,
  **70,824 CCK** (`am_timing.h:115`, `AM_TIMING_CCK_PER_FRAME_PAL`; ADR-0040's
  C-IL3), and no A3 stage sets LACE. The target confirms it: Kickstart prints
  `frame=250` at t = 5 s, `frame=500` at 10 s and `frame=3004` at 60 s
  (`05-R0454a2_bootA_ks_target.log:110,111,121`), which is 70,824 and not
  71,051. Consequence: the phase advance is 0.32441, not 0.338, so the
  regression's jumps are **83.05** and **172.95** pairs, not 86.6 and 169.4.
  "The trigger sits at the regression's smallest jump, 86 pairs" (`:1762-1763`)
  and "**Every** field then jumps by … ≈ 86.6" (`:1760-1761`) are therefore
  false as written. **The trigger still works** — the max over the window is
  carried by the wrap jumps, ≈ 173 — but its stated reason must be replaced.
- **C-2 (the correct-run bound's terms).** The production-granularity term
  ⌈S/64⌉ is **spurious**: `gov_field_paced` computes the deadline from
  `m->timing.cck` itself (`main.c:648`, `:586-595`), which is the same cck the
  tap has produced to (`am_bus.c:180`, one pair per 64 CCK), so a long model
  step moves production and the deadline together and cancels in `q_dl`. With
  it fall the "S ≤ 3,200 CCK" limit and the Gate 3 obligation to print
  `max_step_cck` on the scale and R-PO — an obligation that would put a
  per-step compare inside `guest_measure_pacing`, i.e. inside D8.6's own
  capacity run (binding at ≥ 115, read 122) and inside ADR-0052 D5's overhead
  subtraction, whose other side (`guest_measure_busy`) would not carry it.
  Separately, "truncation and the DMA-pair offset: 1 pair" understates the
  quantisation (≈ 5 pairs across five independent floors). The numeric bound
  survives at ≈ 39 (46 on Kickstart); its derivation does not.
- **C-3 to C-6**: the undefined reading zone between the bound and 86; one
  mutant that is equivalent as specified; the signed print path; the R0459
  music stage now running on the DMA path inside the A3 images.

**What holds, and is better than revision 3 claims.** The lead mechanism is
not merely a hypothesis: at the sample instant production is `cck_now`/64 by
construction and consumption is the PWM's clock, so a dip in the sampled
queue that is not a lead dip requires a **counting or delivery** anomaly
(a hold, a ring drop, a bad `TXFR_LEN` read) — all of which D8.2, the drop
counters and `q_dl` itself would show. That makes `q_dl` a sharper instrument
than A3.5 claims, and it is worth saying so.

---

## 1. What revision 3 changes, and whether it needs its own ADR

- **What changes.**
  - One acceptance clause of a Platform Output ADR (D8.5's band clause), plus
    D8's dispositions for one harm.
  - Instruments: `rs_step_end`, `rs_step_mean5`, the leads, and the
    lead-corrected queue `q_dl` with its three statistics.
  - One new HAL-internal call (`am_audio_rpi4_field_lead`) and one new pure
    translation unit (`am_audio_rs_window.c/.h`).
  - Nothing in D1–D7; no machine state, no CPU state, nothing in `src/machine`.
- **No new ADR (§7.5),** and this is a conclusion, not a default. A3 corrects
  ADR-0056's own pre-declared reading, exactly as A1 and A2 did; it creates no
  new component relationship (the lead already exists inside the governor —
  A3 only hands over a number the governor already computes), no new owner of
  state, and no new boundary. The one change that *would* need architectural
  treatment — removing the lead term at its source by lead-correcting the
  controller's observable — is explicitly excluded and deferred to its own
  release under §28.3 (alternative (g), `:1664-1668`). Splitting an
  acceptance criterion from the decision it accepts into a second ADR would be
  the worse structure.
- **§28.3.** Carrying A3 in R0454 is right and is stated in A2's words
  (`:1300-1302`).
- **Boundaries touched, and how.**
  - **§14.2 / §14.3 (layer responsibility, no leakage):** untouched. No model
    code changes; `q_dl` is computed from HAL-side quantities only.
  - **§14.4 (HAL):** the governor (`main.c`) and the device (`am_audio_rpi4`)
    are both HAL-side. The new unit lives in `src/hal/rpi4` and is pure; it is
    compiled for the host as well, with precedent in `test_pwm_dma_chain.c`'s
    `#include` of `am_pwm_dma_rpi4.c` (`releases/.../tests/host/test_pwm_dma_chain.c:52`).
    The purity must be enforced, not only asserted (m-5).
  - **§15.6 (state ownership):** the device owns the window statistics and the
    snapshot; the governor's deadline stays file-static in `main.c` (ADR-0016
    C10). The lead crosses by value through one declared call. The pairing of
    a lead with the controller call's own sampled fill is specified
    (`:1716-1717`), which is what §15.6 requires here.
  - **§16.2 / §16.3 (isolation, hidden coupling):** one explicit call declared
    in `am_audio_rpi4.h`; no shared globals, no hidden ordering beyond the one
    stated ("right after the controller's sample, on paced fields only").
  - **§6.5 (smallest correct change):** moving A2's `rs_step_min`/`max` and
    `min5`/`max5` into the pure unit is, in my judgement, **inside** §6.5. It
    is R0454's own unfrozen code; it is the smaller of the two ways to get the
    new statistics under a host test (the alternative is host-building
    `am_audio_rpi4.c`, whose producer, snapshot and timer reads are MMIO and
    inline asm); and it closes A2's own gap — those two counters have never
    been host-checked (`gate3_addendum_a2.md:10`). Its price is a layout
    change, which A3 already discloses as a mover of clause 1's end sample
    (`:1543-1545`).

## 2. Attempt 2's findings, disposed

| Attempt 2 | Revision 3 | Disposition |
|---|---|---|
| **B-1** the ratified model's coverage of R-PO | `:1358-1364`: "R-PO's binding had no model. It was a pre-declared extension", A2.2(3) quoted; the over-full start "never modelled"; `:1351-1357` restates the model's two cases and the scale-only pass; `:1475` "Why the scale's model predicted a pass" | **DISPOSED**, to the letter of the remedy |
| **C-1** upper extremes are D6's settle | `:1447-1460`, including "R-PO's upper failure, 65,623 above 65,561, is therefore its over-full start decaying. It is not jitter", labelled "a model, hypothesis-grade"; register magnitudes split lead/settle `:1673-1677`; R-PO's start state registered as row 3 `:1698-1705` | **DISPOSED** |
| **C-2** the polled image is not like-for-like | `:1636-1652`: (d) rejected in revision 3, with the differing start states, the model's misfit ("orders of magnitude"), and the scarcest-resource argument | **DISPOSED** (the departure judged in §2.1) |
| **C-3** two triggers cannot discriminate | `rs_dmax5`/164 and the lead-identity trigger are gone; replaced by `q_dl` `:1719-1723`, its bound `:1740-1755` and the 86-pair trigger `:1756-1767` | **DISPOSED IN SUBSTANCE.** The replacement is the right instrument; its two figures are mis-derived (**C-1, C-2** below) |
| **C-4** contract and host checks | the lead contract `:1710-1718`; the pure unit `:1770-1781`; the host test `:1782-1791`; the mutation set `:1792-1798`; `rs_out5` dropped | **DISPOSED.** One mutant is equivalent as specified (**C-4** below) |
| **C-5** evidence presented as stronger than it is | "The sensitivity is exact" with its four qualifiers `:1403-1408`; "What the dips then imply … These are lower bounds" `:1414-1419`; "up to 1,846 µs … isolated to the flip by the F/B contrast" `:1422-1425`; "R-PO's 2.9 ms needs a share of compute time as well" `:1429-1430`; "This is a hypothesis for these readings" `:1444`; (c) "on A3.1's hypothesis" `:1630` | **DISPOSED**, and the two corroborations are added and labelled model-grade `:1431-1443` |
| **C-6** D8's dispositions amended without listing | Amends `:1307-1308`; A3.2(4) narrowed to wobble `:1561-1587`, with "Everything else stays as ratified", clicks and gaps in item 1's class, Kickstart's D8.1 in item 1's class, and "Its limit, stated" | **DISPOSED** |
| **C-7** the live slowdown row | `:1807-1815`: "The unattributed slowdown row … has fired: R0375 read 3.21× on the R0459 image"; images staged only after the activity's reading; "A D8.6 reading under 115 is a failure (A2.3). No exception is pre-declared"; a layout remedy is its own release, merged first | **DISPOSED** |
| **C-8** the window mean; the lead-term residual | (f) `:1657-1663`; (g) `:1664-1668`; register row 2 with magnitudes, owner and three triggers `:1687-1697` | **DISPOSED** (one wrong clause inside (f): m-2) |
| **C-9** Decision 1 must carry its trade | `:1846-1856`: weak, "every recorded end value meets it, crackling runs included", fragile per image, the window not bound, "Your ear becomes the binding guard" | **DISPOSED** |
| m-1 "the B control runs" | `:1333-1336` treatment vs control | DISPOSED |
| m-2 the in-run prints | `:1426-1428` (38–40 characters, 6–8 past the FIFO, 0.5–0.7 ms, 18–25 units) | DISPOSED |
| m-3 cite N-5(b) | `:1476-1479` | DISPOSED |
| m-4 "every adjustment" | `:1588-1591` (the adjustment count is the field count; magnitudes reported) | DISPOSED |
| m-5 image 2's music stage | `:1821-1825` — both images carry it, with the 30 s before R-PO's thermal control | DISPOSED (and it raises C-6 below) |
| m-6 image 3's readings | moot: image 3 dropped | DISPOSED |
| m-7 the run sheet's markers | `:1832-1839`, with a **deliberate departure** (§2.1) | DISPOSED |
| m-8 "the spread of four samples" | `:1339-1340`, `:1469-1470` — the width comes from gap-shifted runs, the clean edge is two samples | DISPOSED |
| m-9 asymmetry and per-image fragility | `:1531-1539`, `:1540-1549` | DISPOSED |
| m-10 cross-reference "rescues nothing" | `:1483-1486` | DISPOSED |
| m-11 a mutation set | `:1792-1798` (six mutants) | DISPOSED (see C-4) |

### 2.1 The two deliberate departures

- **m-7's run marker, replaced.** Revision 3 says R-PO's paced run "is the
  third run: it starts after the first `[pacing run]` line (the capacity run's
  end) and ends at the second" (`:1833-1834`). **This is right and attempt 2
  was wrong.** `guest_measure_pacing` prints `[pacing run]` *after* `run_end()`,
  at each run's end (branch `guest.c:523`, `:537`); the busy+output run before
  it goes through `guest_measure_busy`, which prints `[run]` (branch
  `main.c:1578`, `:1585`, `:1599`). The final capture shows exactly that
  order: `[run]` at `06-R0454a2_bootB_rpo_target.log:141`, then `[pacing run]`
  at `:142` (capacity) and `:143` (paced, `wall_ms=37995`). Attempt 2's "after
  the second `[pacing run]` line" would have pointed the listener at silence
  after the run. The departure is sound.
- **C-2's alternative, rejected rather than taken.** Attempt 2 offered two
  routes: name a settle-free statistic and have the owner derive the bound on
  it, or give image 3 the DMA path's start state. Revision 3 takes the first
  and rejects the image (`:1636-1652`). **Sound.** The reasons are the right
  ones and are evidenced: D3's prefill is the DMA path's alone (branch
  `am_audio_rpi4.c:228-232`; the polled path starts empty), R-PO's polled run
  would start over-full with the ring alone, and `q_dl` is its own reference
  because it removes the lead term by construction. The scarcest-resource
  argument (Francesco's standing rule for target sittings) applies with full
  force. I would have reached the same conclusion.

## 3. Citation integrity (every revision-3 citation, opened)

| # | Revision 3 says | Source, as read | Result |
|---|---|---|---|
| 1 | 65,508/65,561 at `06-R0447…:13,16`; 65,508/65,541 at `07-…:9,12` | exact | ✓ |
| 2 | the two 65,508s are A (no flip, boot 9) and F (flip + drain in the mailbox wait, boot 10) | `06-…:11-13`, `07-…:6-9` | ✓ |
| 3 | B runs heard crackle (`06-…:2-5`, `07-…:2-5`); boot 9's B "= paced WITH the flip" (`06-…:10`); boot 10's B the control, 7 empties, 1,846 µs (`07-…:12`) | verbatim and exact | ✓ (m-1 repaired) |
| 4 | R0447's band runs had no in-run prints; today's scale prints ten | `06-…:11-16` (no `[scale] second` lines); `05-R0454a2…:86-95` (ten) | ✓ |
| 5 | N-5, `gate2_review_attempt3.md:225-227` | verbatim | ✓ |
| 6 | N-5(b), `:237-241` ("the same happens on today's ring-only path") | verbatim | ✓ |
| 7 | attempt 3's model had a scale-like and a Kickstart-like case (`:136-140`); "stays at 65,509–65,522 from second 6" (`:139`, `:235-236`) | three rows, two kinds; the quotation is at `:236` inside the `:235-236` range | ✓ |
| 8 | A2.2(3): "R0447 measured its band on the scale alone. D8.5 extended it to R-PO by pre-declaration" | ADR `:1157-1158`, two bullets joined | ✓ |
| 9 | "A2.1 carried this as a hypothesis, with `ring_dropped=194` and `rs_step_max` at the clamp, 66,847 (`06-…:146,156`)" | the log carries 194 (`:146`) and 66,847 (`:156`); **A2.1 itself carries the hypothesis with boot 4's `ring_dropped=280`** (ADR `:1057-1061`; `04-…:146`) | figures correctly located; the attribution wording is loose: **m-1** |
| 10 | whole-run minima 65,456 (`05-…:99`), 65,460 (`06-…:99`), 65,408 (`06-…:156`), each also the from-5 s minimum | exact | ✓ |
| 11 | end steps 65,514 (boots A and B), 65,512 (R-PO); 54–104 units under | `05-…:97`, `06-…:97`, `06-…:146`; 58/54/104 | ✓ |
| 12 | boots 3–4: 65,514 (`03-…:97`), 65,513 and 65,511 (`04-…:97,146`) | exact | ✓ |
| 13 | 25 end values R0446–R0459, both paths; crackling 65,541/65,548/65,561; 65,531 with 33 underruns; 21 of 25 in 65,508–65,514 | swept: 25 exactly; 21 in range; `05-R0447…:12`, `06-R0447…:8` (LISTEN C, `underruns=33`) | ✓ |
| 14 | the sample in `gov_present_and_track`, after compute and flip, before the throttle wait (branch `main.c:600-606`, `:646-652`) | `:604` flip, `:606` controller, `:653` the throttle loop | ✓ |
| 15 | `gov_deadline` maps the instant to wall time (branch `main.c:586-595`) | exact | ✓ |
| 16 | the law `err × 41 / 64` in `am_audio_rpi4_elastic_field` | branch `am_audio_rpi4.c:796-797` | ✓ |
| 17 | 35.5 units per ms = 41/64 × 55.44 | 35.52 | ✓ |
| 18 | "One field's step, even at −100 units, moves the real queue by about 1.7 samples, 100/65,536 × 1,110.6" | 1.69; **1,110.6 pairs per field embeds the wrong field length** (1,107.05 at 70,824) | figure right, constant wrong: **C-1** |
| 19 | the flip's mailbox wait "up to 1,846 µs … isolated to the flip by the F/B contrast (29 µs against 1,846 µs)" | `07-…:9,12` | ✓ (C-5 repaired) |
| 20 | the scale's lines 38–40 characters, 6–8 past the 32-entry FIFO, 0.5–0.7 ms, 18–25 units | counted on `05-…:86,95`; BCM2711 §11.1's 32×8 FIFO as A2.2(1) cites it; 6–8 chars = 0.52–0.69 ms × 35.5 | ✓ |
| 21 | the two corroborations are "the attempt-2 reviewer's arithmetic on this ADR's constants … model-grade (`gate2_review_a3_attempt2.md` §4, Appendix A.3)" | attempt 2 §4 and A.3 carry both, under the heading "from the ADR's own constants and captures, not fitted" | ✓ as an attribution; the second corroboration's own arithmetic rests on the wrong field length: **C-1** |
| 22 | Kickstart: ≈ 190 characters (A2.2(1)), 13.7 ms + up to 1.85 ms, dip 487–553; capture 469–520 below 65,512 (`05-…:123`) | A2.2(1) `:1114`; (190−32)×10/115,200 = 13.7 ms; 65,043 and 64,992 at `:123` | ✓ |
| 23 | R-PO `final_fill` = 2,110 (`06-…:157`); end step 65,512 implies 2,265–2,266; difference 155 pairs = a last-field lead of ≈ 2.8 ms; capacity 1.22 leaves ≈ 3.6 ms | `:157` exact; the inversion of the law is exact; **the 2.8 ms rests on attempt 2's "423 CCK after a field boundary", which is 6,098 CCK at the true field length — the lead is ≈ 3.1 ms** | **C-1** |
| 24 | the settle: gain 0.01086, decay 0.0653 over 250 fields; scale predicted ≈ 65,527 against `rs_step_max5` 65,528/65,529 (`05-…:99`, `06-…:99`); R-PO 66,847 at the prime and 65,617 at 6 s against 65,623 | attempt 2 Appendix A.1 carries all four; recomputed at the true field length: 0.01082 and 0.0659, predictions unchanged to the unit | ✓ in substance; constants per **C-1** |
| 25 | D8.5 "the controller's sampling instant moves with each field's compute time" (`:509-510`) | verbatim | ✓ |
| 26 | the tap 3,546,895/64 = 55,420.23 (`0046-hal-audio-sink.md:146`); the PWM 27 MHz/487 (`PWM_RANGE` 487, DIVI 2); nominal ≈ 65,511 | `:146` carries "3,546,895 / 64 = 55,420 pairs/s"; branch `am_audio_rpi4.c:141,143`; 65,510.89 | ✓ |
| 27 | polled references 65,510 ×6 (scale) and 65,512 ×2 (R-PO), each located | every line opened; each is the named stage | ✓ |
| 28 | 2.9 units = about 0.08 ms of lead | 2.89/35.5 = 0.081 | ✓ |
| 29 | ANNEX §A.3 `:117-118` | verbatim; the heading is §A.3 | ✓ |
| 30 | A2.2(2)'s quotation (`:1143-1144`) | verbatim | ✓ |
| 31 | (c): 0.25 % is D6's figure, which Alternative (I) would have accepted and the ADR rejected for D6; R-PO's spread 0.33 % | ADR `:340-343`, `:639-641`; 215/65,536 = 0.328 % | ✓ (m-1 of attempt 1 repaired) |
| 32 | register magnitudes, all from-5 s, incl. Kickstart 65,043 and 65,522 | `05-…:123`, `06-…:99,156` | ✓ |
| 33 | row 2's sizes: ≈ 0.16 % on R-PO; ≈ 0.72 % at a Kickstart status print (65,043 against 65,512) | 104/65,536 = 0.159 %; 469/65,536 = 0.716 % | ✓ |
| 34 | `max_step_cck` = 248, Kickstart's longest measured step, final boot A | `05-…:110` | ✓ |
| 35 | "A field lasts 71,051 / 3,546,895 s = 20.032 ms and a segment 4.6175 ms" | arithmetic exact; **71,051 is the long PAL field and is not this model's non-interlaced field** (`am_timing.h:115` = 70,824; ADR-0040 C-IL3; `05-…:110,111,121`) | **C-1** |
| 36 | the slowdown row has fired; R0375 read 3.21× on the R0459 image; D8.6 binds at ≥ 115; boot B read 122 | state file `:280`; `06-…:144` | ✓ |
| 37 | `main` carries R0449, R0456, R0458 and R0459 | state file `:354-363`; merges `c31130ce`, `11b69b79`, `132f71e1`, `cac3c98b` | ✓ |
| 38 | R-PO's paced run is the third run, between the first and second `[pacing run]` lines; ≈ 38 s of the busy guest's looped sample on one channel (`tests/execution/busy.c:20`) | branch `main.c:1578-1601`; `guest.c:537`; `06-…:141-143`; `busy.c:19-20` "one audio channel playing a looped sample" | ✓ |
| 39 | R0459's music stage lies outside the Kickstart-only block and runs before R-PO's thermal control | `main.c:1268` against `#ifdef AMINDS_KICKSTART` at `:1312`; `:1450` | ✓ |
| 40 | the milestone objective, `HISTORICAL_BOOT_MILESTONE_STATE.md:12` | verbatim | ✓ |
| 41 | Francesco's disposition, option 1 of two, "serve un A3 e un'altra sessione sul Pi", recorded verbatim | `gate4_target_bootB_final.md:73-83` | ✓ |
| 42 | §28.3 in A2's words | ADR `:975-976` | ✓ |

**No citation misattributes its source.** Row 9 is a wording looseness, not a
§6.4 failure: the figures carry their own correct locator, and A2.1 does carry
the hypothesis (with boot 4's number). Row 35 is not a citation at all — it is
an unsourced constant that the model's own constant contradicts, which is why
it is a condition under §7.2 rather than a §6.4 blocker.

## 4. Are the derivations right from the code?

### 4.1 `q_dl` and its bound

**The construction is right, and cleaner than A3 says.** With the tap
publishing one pair per 64 CCK inside the bus step (`am_bus.c:180`) and the
deadline computed from the *same* `m->timing.cck` (`main.c:648` calling
`:586-595`), the algebra is:

- sampled queue at field *k*: `Q(t_k) = P(cck_k) − C(t_k)`;
- `q_dl = Q(t_k) − r·L_k = P(cck_k) − C(D_k)`, r = 55,441.5 pairs/s.

So `q_dl` is "production at the model's own instant, minus consumption at that
instant's wall-clock image". It is independent of when the host actually got
there. That is exactly what A3 wants, and the integer form
(`L × 110,883 / 2,000,000`, 64-bit) is the right arithmetic with the right
sign (`:1719-1723`).

**A consequence worth stating in the ADR.** Because production is tied to
`cck_now` and consumption to the PWM clock, a dip in the *sampled* queue can
only come from (a) a smaller lead, (b) consumption that is not the PWM's rate
(a hold, a stall, an underrun — all bound by D8.2), or (c) a counting error
(ring drops, a `TXFR_LEN`/`CONBLK_AD` read that falls back to 0). A3.1 calls
the lead account "a hypothesis for these readings" (`:1444`); it is stronger
than that — it is the residual after D8.2 and the drop counters. Saying so
costs nothing and is honest in the other direction for once.

**The bound's terms, one by one** (`:1740-1755`):

| Term as written | As derived from the code | Verdict |
|---|---|---|
| the real queue's change per field ≤ 2 pairs at \|step − eq\| ≤ 110 | `Δq_dl = r·T·(s_eq − s_k)/65,536`; at T = 19.968 ms that is \|dev\|/59.2 pairs, so 2 pairs holds to **118** units. R-PO's own window maximum, 65,623, is **112** units above the nominal 65,511, i.e. outside the stated 110 | right figure, wrong stated condition (**m-3**) |
| the FIFO's uncounted content ≤ 32 pairs | 64 words (R-AD3; D8.10 read 568 µs, `05-…:102`); conservative, since `fifo_full_seen` = 0 on every DMA run implies a level comparison near 7 words | ✓ |
| the production granularity ⌈S/64⌉ | **spurious.** The deadline is computed from `m->timing.cck`, the same cck production stands at; the overshoot past the frame boundary moves both and cancels. What is left is the tap's own floor, ≤ 1 pair | **C-2** |
| truncation and the DMA-pair offset: 1 pair | five independent floors enter a *difference*: the tap (1), the ring's `rs_frac` (1), the µs→pairs truncation (up to 2 across a sign change), `TXFR_LEN`/8's half-pair (0.5), one in-flight DMA pair (1) → ≈ 5 | understated (**C-2**) |

Net: ≈ 32 + 2 + 5 = **39 pairs, independent of S** (≈ 46 on Kickstart, where
the first term grows to 9 at a 520-unit dip). The published numbers survive;
their derivation must be rewritten.

**What is *not* missing, checked explicitly.** The producer moving pairs from
the ring to the chain does not jump `q_dl`: the whole queue counts both, and a
refill changes it by 256 × (65,536 − step)/65,536 ≈ 0.1 pair at equilibrium
(branch `am_audio_rpi4.c:786`; `am_pwm_dma_rpi4.c:544-588`). The resampler's
fractional position is a sub-sample term. `gov_deadline`'s integer division
costs under one timer tick. Holds and ring drops are excluded or counted —
though see m-4 on *when* the drops are counted.

### 4.2 The sawtooth

`256 / 55,441.5 = 4.6175 ms` ✓. The field is the error: 71,051 CCK is
313 × 227, the **long** PAL field. `am_timing.h:115` defines
`AM_TIMING_CCK_PER_FRAME_PAL` = **70,824** (312 × 227) and states that a long
field exists only while LACE stands; `am_timing.c:189,195` forces the flop to 0 at
every wrap that finds LACE clear (C-IL3). The scale writes no BPLCON0; the
busy guest writes `BPLCON0 = 0x1200`, LACE clear (`tests/execution/busy.c:195`);
Kickstart 1.3's boot screens read `bplcon0=$2302`/`$0302`, LACE clear
(`05-…:110-121`). The same capture settles it arithmetically: `frame=250` at
t = 5 s, `frame=500` at 10 s, `frame=3004` at 60 s are 70,824-CCK fields
(71,051 would give 249, 499 and 2,995).

Re-derived: T = 19.9679 ms, T/segment = 4.32441, phase advance **0.32441**,
so the sampled sawtooth jumps by **83.05 pairs** on a field without a wrap and
by **172.95** on a field with one (about one field in three).

**Does 86 still separate a regression from a correct run?** Yes, but not for
the stated reason. `q_dl_dmax5` is a **maximum** over ≥ 200 fields, and a
ring-only observable produces wrap jumps of ≈ 173 in roughly a third of them;
even with the correct-run terms subtracted the smallest such jump is ≈ 134.
So the separation interval is **(39, 134]**, and 86 sits inside it with margin
on both sides. What is false is "the trigger sits at the regression's smallest
jump" and "**every** field then jumps by ≈ 86.6" — the smallest jump is 83.05,
below the trigger.

**Falsifiability and §7.2.** The trigger is pre-declared, numeric, and
falsifiable. After C-1 it is also free of magic: it must be derived as a value
inside the separation interval, with both ends stated. One more thing is
needed for it to be a *reading*: the zone between the correct-run bound (39 /
46) and 86 is undefined today (**C-3**). And the ADR's own refutation claim —
"If A3.1's lead derivation is wrong, `q_dl` keeps the raw dips (about 160
pairs on R-PO) and fires it too" (`:1765-1766`) — is decisive on R-PO but not
on the scale, whose raw dips of 54–58 units are 84–91 pairs and straddle 86.
The three-zone reading of C-3 repairs that too.

## 5. Changing a criterion after a failed reading

**The disclosure is complete and accurately attributed.** N-5 and revision 4's
response; the model's coverage stated exactly (scale-like and Kickstart-like),
R-PO's binding named as an unmodelled pre-declared extension; the divergence,
with the whole-run minimum after 5 s on all three binding readings; revision
1's "slow settle" withdrawn on the record; the seen data in full (six DMA
values, 25 repository values, the 21/4 split); Francesco's options verbatim,
and the fact that option 1 was itself "serve un A3 e un'altra sessione sul Pi".
I looked for what a reasonable owner would still be missing and found nothing.

**The argument is outcome-independent.** Its two legs — the sensitivity
(41/64 × 55,441.5, from two register constants and the controller's law) and
the settle's decay (D6's own gain) — do not depend on where the final
session's values fell. The one leg that *does* touch the outcome, "every
recorded end value meets the new clause", is disclosed as a weakness of the
new clause rather than used as a strength (`:1483-1486`, `:1538-1539`).
"Structurally mis-aimed … A3 corrects it before a new reading, and excuses
nothing" (`:1611-1613`) is the honest framing, and A2.2(2)'s precedent is
distinguished rather than borrowed.

**Two residues.** First, the correction now rests, in one place, on a constant
the model contradicts (C-1) — which is precisely the kind of thing an
outcome-independent argument cannot afford, because it is the part that is
supposed to come from the code. Second, revision 3 re-uses the attempt-2
reviewer's arithmetic as corroboration; that is legitimate and labelled, but
it inherits that reviewer's field length. Both are repaired by C-1.

## 6. Test design and scope

**Clause 1.** Power and fragility are stated to the letter of attempt 2's m-9,
including the asymmetry (3 units down, 50 up) and that the fragility is per
image, not per boot. One addition is worth making at Gate 3 rather than now:
the end sample's field is a *normal* field on the scale (the last per-second
print lands at second 10, at the run's end, and second 9 falls in field ≈ 450),
which is why the DMA scale reads 3 units above nominal rather than at it.

**Decisions 1 and 2 as trades.** Decision 1 carries the whole trade, including
that the owner's ear becomes the binding guard. Decision 2's recommendation
(report-only) is the right one and is more clearly right after C-1 and C-2:
the instrument has never run on silicon, and two of the bound's four terms
need rewriting. Binding it now would risk failing the DMA path a second time
on an observation term no one has seen.

**The Gate 3 scope** is inside the HAL (§1) and is complete except for four
things: the spurious `max_step_cck` obligation (C-2), the signed print path
(C-5), the music stage's integration (C-6), and the purity/registration
clauses (m-5). The mutation set has one mutant that cannot be killed as the
statistics are specified (C-4).

**The re-read's run sheet.** One sitting, two boots, D8.1 by ear on both
binding stages with the wobble item named, R-PO's paced run identified by the
right markers, D8.7 on the sheet, every D8 item read, D8.6 included and a
failure a failure. That is the right shape, and it respects the rule that
target sittings are the scarcest resource. One observation, not a condition:
the A3 path now needs the speed-variance sitting first
(`research/Target_Speed_Variance/plan.md`, seven boots of about 15 s). If that
reading exonerates image layout (controls move together), nothing needs to be
rebuilt — so if the A3 images are staged *before* that sitting and simply not
read unless the layout verdict allows, the two readings could share one
sitting. Worth offering to Francesco as a saving; it changes nothing if he
prefers the sequential order.

## 7. Completeness and consistency

- **The Amends list** (`:1304-1314`) now covers D8.5, D8's counter list, D8's
  dispositions paragraph, A2.2(3)'s band bullet, D3's prefill rationale, D9
  decision 3, A2.5's G4T row and the live register's R0454 row. The
  "Unchanged" list no longer contradicts A3.2(4).
- **A2.5's other row — the in-run print budget — is not dispositioned**, and
  the A3 images fire its own trigger ("a stage that adds in-run prints"): the
  music stage is new on the DMA path (C-6).
- **The live register.** The R0454 row (`:359`) already records revision 3 and
  this attempt; rows for A3 are stated as written at ratification (`:1670-1671`),
  which follows this project's convention. The slowdown row (`:280`) is
  reconciled. Residual rows carry owners and triggers, as the standing rule
  requires — except that row 2's trigger "`q_dl` confirming the lead
  derivation" has no stated reading (C-3).
- **The status line** (`:3`) is accurate: PROPOSED, revision 3, after two
  FAILs.
- Nothing in A3 contradicts D1–D7, A1 or A2 as ratified.

## 8. Priority order (§7.3)

- **Historical Fidelity.** A3 removes the only instrumented bound on sub-clamp
  modulation and replaces it with the owner's ear plus a report-only
  instrument. It pays for that by registering the fidelity cost it discovered
  — host timing in the output's pitch, ≈ 0.16 % per field on R-PO and ≈ 0.72 %
  at a Kickstart status print — with an owner and three triggers (row 2), and
  by keeping the clamp binding. Removing the term at source is correctly
  deferred to its own release (§28.3). This is the right order of operations:
  fidelity is not traded away, it is measured and owned.
- **Architectural Correctness.** Comparing an end-of-run value with an
  end-of-run band is correct test design; so is refusing a reference image
  that is not like-for-like.
- **Maintainability.** A pure statistics unit with a host test and a mutation
  set is a maintainability gain over the instrument it replaces, and it closes
  A2's untested pair.
- **Reproducibility.** Clause 1 is reproducible per image and says so.
- **Performance.** The per-field cost is one timer read and a few integer
  operations. The one performance risk is the one C-2 removes: a per-step
  compare inside D8.6's own capacity run.
- **Development Convenience** decides nothing here, correctly.

---

## 9. Findings

### BLOCKING

**None.** Every citation was opened and each says what revision 3 attributes
to it. I considered classifying C-1 as blocking, because a pre-declared
threshold whose stated derivation is false touches §7.2 directly, and rejected
it: 71,051 is not a citation to a document that fails to carry the claim (the
2026-09-06 ruling's subject), the corrected constants leave the decision and
the trigger intact, and the remedy is fully specified below.

### CONDITIONS

**C-1 — The field length is the long PAL field; the sawtooth signature and
three derived figures must be recomputed.**
- **Evidence.**
  - `:1758-1759`: "A field lasts 71,051 / 3,546,895 s = 20.032 ms".
  - `include/aminds/am_timing.h:115`: `AM_TIMING_CCK_PER_FRAME_PAL` = 70,824,
    with `:87-110` stating that the per-frame total is the **short** field's
    and that no long-field constant exists; `src/machine/am_timing.c:189,195`
    forces the field flop to 0 at a wrap that finds LACE clear (C-IL3).
  - No A3 stage sets LACE: the scale writes no BPLCON0; `tests/execution/busy.c:195`
    writes `BPLCON0 = 0x1200`; Kickstart reads `bplcon0=$2302`/`$0302`.
  - Target confirmation: `05-R0454a2_bootA_ks_target.log:110,111,121` —
    `frame=250` at t = 5 s, `frame=500` at 10 s, `frame=3004` at 60 s.
  - Recomputed: T = 19.9679 ms; T/segment = 4.32441; jumps **83.05** and
    **172.95** pairs; pairs per field 1,107.05; per-field gain 0.01082; the
    250-field decay 0.0659.
- **Why it matters.** It is the one figure revision 3 adds that is supposed to
  come from the code, and it carries the new trigger's stated reason.
- **Remedy.**
  1. Replace 71,051/20.032 ms with 70,824/19.968 ms, citing
     `AM_TIMING_CCK_PER_FRAME_PAL` and ADR-0040's C-IL3, and stating that the
     stages run non-interlaced.
  2. Restate the signature: "every field jumps by 83.05 pairs, and by 172.95
     at a wrap, which falls on about one field in three; `q_dl_dmax5` is a
     maximum, so the regression shows through the wrap jumps."
  3. Derive the trigger from the **separation interval**: above the correct-run
     bound (39; 46 on Kickstart) and below the smallest wrap jump less that
     bound (≈ 134; ≈ 127 on Kickstart). State the chosen value inside it — 86
     qualifies — with that reason, and delete "sits at the regression's
     smallest jump" and the "S ≤ 3,200 CCK" sentence (C-2).
  4. Correct the two derived figures that embed the old field: 1,110.6 →
     1,107.05 pairs per field (`:1410`), and the gain/decay pair (`:1450-1451`);
     neither changes a conclusion, and both should say so.
  5. Correct the second corroboration (`:1440-1443`): R-PO's run ends **6,098**
     CCK after the last field boundary (1,903 short fields), not 423, so the
     partial field produces ≈ 95 pairs in ≈ 1.4 ms of wall time and the implied
     last-field lead is **≈ 3.1 ms**, against the capacity-implied ≈ 3.6 ms.
     The corroboration gets *better*, and should be shown at its true value.
  6. Script the host test's sawtooth case at the true phase advance (0.32441),
     and add a no-wrap case that must stay below the trigger — that is what
     makes the threshold's semantics testable.

**C-2 — The correct-run bound's ⌈S/64⌉ term is spurious, and with it a Gate 3
obligation inside a binding measurement.**
- **Evidence.**
  - `:1746-1748`: "the production granularity: the field callback fires on the
    first step after the frame changes, so ⌈S / 64⌉ pairs".
  - Branch `main.c:648`: `uint64_t deadline = gov_deadline(m->timing.cck);` —
    the deadline is computed from the cck the callback fires at, and
    `:586-595` maps exactly that cck. `src/machine/am_bus.c:180` publishes one
    pair at every `cck % 64 == 0`. So the overshoot past the frame boundary
    moves production and the deadline together; in `q_dl` it cancels, leaving
    the tap's own floor of ≤ 1 pair.
  - `:1751-1753` ("The scale and R-PO do not print S. So A3.5's Gate 3 prints
    `max_step_cck` on both") would add a per-step compare to
    `guest_measure_pacing` (branch `guest.c:604-625`), which runs **both**
    R-PO's capacity run — D8.6, binding at ≥ 115, read 122 — and the paced run,
    while ADR-0052 D5's overhead subtraction takes its other term from
    `guest_measure_busy`, which would not carry it.
  - `:1755` ("truncation and the DMA-pair offset: 1 pair") understates a
    difference of five independent floors (≈ 5 pairs; Appendix A.3).
- **Remedy.**
  - Restate the bound with four terms and no S: the real queue's change
    (\|dev\|/59 pairs), the FIFO (≤ 32), the quantisation (≈ 5, itemised), and
    note that holds and drops are excluded by D8.2 and counted.
  - Keep the numbers: ≈ 39 pairs, ≈ 46 on Kickstart; say that they no longer
    depend on the stage's longest step, and delete the `max_step_cck`
    obligation for the scale and R-PO from the Gate 3 addendum.
  - If the author prefers to keep `max_step_cck` for its own sake, it must be
    justified separately and kept out of `guest_measure_pacing`'s timed path,
    with its cost on D8.6 stated.

**C-3 — The reading of `q_dl_dmax5` has an undefined zone, and row 2's
"confirming" has no criterion.**
- **Evidence.** `:1680-1685` fires row 1 at ≥ 86; `:1740-1755` derives a
  correct-run bound of 39 (46); nothing says what a reading of, say, 55 means.
  `:1695-1697` makes row 2's trigger "`q_dl` confirming the lead derivation at
  the re-read" without saying what confirms it. On the scale, the raw dips a
  failed lead derivation would leave are 84–91 pairs, which straddle 86.
- **Remedy.** Pre-declare three zones, per stage:
  - `q_dl_dmax5` ≤ the correct-run bound → the lead derivation is confirmed on
    silicon (row 2's trigger fires; row 1's reference is supplied);
  - bound < `q_dl_dmax5` < 86 → an unmodelled term: the bound's own derivation
    is refuted, and the owner investigates before any window bound is set;
  - ≥ 86 → row 1 fires (a D6 regression, a failed lead derivation, or a drop
    or read anomaly).

**C-4 — One mutant of the mutation set is equivalent as the statistics are
specified.**
- **Evidence.** `:1794-1795` requires the test to kill "3. '≤' in place of '<'
  in a minimum's update". The recorded statistics are values only
  (`q_dl_min5`, `lead_min5_us`, `rs_step_min`/`min5`); nothing is recorded
  *alongside* a minimum, so "≤" and "<" produce identical outputs for every
  input sequence. `:1732-1733` ("so the first field to reach a minimum keeps
  it") describes a property nothing observes.
- **Remedy.** Either record a companion at the minimum (the lead at
  `q_dl_min5`, or its field index) so the rule has an observable consequence —
  and then the mutant is killable — or declare mutant 3 equivalent with that
  reason, as A1.3's Gate 3 did for its two documented equivalents, and drop
  "each of which the test must kill" to "each of which the test must kill,
  except the equivalents named here". While there, consider adding two
  mutants the design does invite: the lead paired with a fresh queue read
  instead of the controller call's sampled fill, and an unpaced field counted.

**C-5 — The signed instruments have no signed print path.**
- **Evidence.** `:1714-1715` and `:1729-1730` make the lead signed
  (`int32_t`), and Kickstart's status fields imply ≈ −10 ms, R-PO's dip a lead
  near zero. Branch `main.c:180` defines `put_dec(uint64_t)` and nothing else;
  `guest.c:86`'s `put_signed` is static to `guest.c`. `:1799-1800`'s static
  clause only checks that `print_d8_line` **references** each new field, so a
  negative lead printed through `put_dec` (a 20-digit number) would pass every
  check and be read for the first time at the sitting.
- **Remedy.** Specify the signed formatting in `print_d8_line` (a signed
  printer in `main.c`, or a sign-and-magnitude pair produced by the pure unit
  and therefore host-tested), and extend the static clause to the sign.

**C-6 — The A3 images are the first to run R0459's music stage on the DMA
path, and A3 does not dispose of it.**
- **Evidence.**
  - `:1821-1825`: both images carry the music stage. The A2 images predate
    R0459's merge (`cac3c98b`), so no DMA-path image has ever carried it.
  - On `main` the stage calls `am_audio_rpi4_init(&g_audio)` (`main.c:1269`),
    the polled signature; the integration must decide which mask it gets.
  - It prints one line per Amiga second in-run (`guest.c`, the music loop) and
    prints **no** delivery line, while a DMA fallback is **sticky for the rest
    of the boot** (D7, `:398-401`): a fallback inside the music would first
    appear at R-PO's or Kickstart's delivery line, after the fact.
  - A2.5's print-budget row names exactly this trigger: "a stage that adds
    in-run prints or a longer wait" (`:1267-1269`).
- **Remedy.** In A3.5, state (a) that the music stage runs on the DMA path
  with the queried mask, (b) that it prints its delivery line (and, if cheap,
  a report-only D8 line) at its end, so a fallback is attributed at its
  source, and (c) that its per-second lines — about 40 characters, ≈ 3.5 ms —
  sit inside A2.2(1)'s budget at the scale's own f₀ = 5 (18.5 ms), which
  disposes of A2.5's row for it. If any of that cannot be shown before the
  images are built, say instead that the music stage is read report-only and
  that a fallback there voids the boot's binding stages.

### MINOR

- **m-1.** `:1361-1363`: "A2.1 carried this as a hypothesis, with
  `ring_dropped=194`". A2.1 carries it with boot 4's `ring_dropped=280`
  (`:1057-1061`; `04-…:146`); 194 is boot B's, correctly located. Reword:
  "A2.1 carried this as a hypothesis on boot 4 (`ring_dropped=280`); boot B
  repeats it, `ring_dropped=194` with `rs_step_max` at the clamp (`06-…:146,156`)".
- **m-2.** `:1660-1663`: "the settle lifts it … about 6–7 units on both stages
  by D6's law, **and more on R-PO's over-full start**". R-PO's 6 units *are*
  the over-full start, decayed over ≈ 1,600 fields (106 × 1/17.3 = 6.1;
  Appendix A.2); from the prefill the lift would be ≈ 0. Delete "and more",
  or say "on R-PO the 6 units are entirely its over-full start, spread over a
  window eight times longer".
- **m-3.** `:1742-1744`: "at most 2 pairs at \|step − equilibrium\| ≤ 110
  units". R-PO's own window maximum is 112 units above the nominal 65,511.
  Write 118, or state the term as \|dev\|/59 pairs.
- **m-4.** `:1756`: "A ring drop after 5 s would add a jump. Drops are
  counted." `ring_dropped` is reset by `am_audio_rpi4_reset_counters`, not by
  the prime (branch `am_audio_rpi4.c:585`, `:621-638`), so a drop inside the
  window cannot be told from one before it — and R-PO's paced run drops at its
  start (194). Either count drops from the prime in the window snapshot, or
  say that the counter bounds the question only when it reads its start-up
  value.
- **m-5.** Two Gate 3 clauses are owed by "a pure, MMIO-free unit": add
  `am_audio_rs_window.c` to `tools/check_rpi4_boot_image.sh`'s no-`uart0_`,
  no-mailbox loop (`:177`) and assert its purity there (no `MMIO32`, no
  `mrs`), and name the CMake wiring — `src/hal/rpi4/CMakeLists.txt:123`'s list
  and a host target in the root `CMakeLists.txt` with the test added to
  `verify`'s dependencies, as `test_pwm_dma_chain` is (`:3233`).
- **m-6.** `:1810-1811`: "The images are staged only after the row's
  measurement activity … has been read" is ambiguous between reading the plan
  and reading the sitting. Write "after that sitting's reading is recorded".
- **m-7.** Say in A3.1 what §4.1 above notes: a sampled-queue dip that is not
  a lead dip requires a hold, a drop or a counting error, each of which is
  counted. It costs one sentence and it is the strongest thing A3 can say for
  its own mechanism.

---

## 10. What this sends backward

- **Gate 0 scope:** unchanged. A3 stays inside R0454's objective, and the one
  change that would leave it (alternative (g)) is deferred to its own release.
- **Gate 1:** revision 4 of A3, applying C-1 to C-6 and m-1 to m-7. C-1 and
  C-2 are re-derivations of two paragraphs; C-3 to C-6 are pre-declarations
  and one scope sentence; the rest is wording.
- **Gate 3's scope changes by:** −`max_step_cck` on the scale and R-PO (C-2);
  +the signed print path (C-5); +the music stage's delivery line and mask
  (C-6); +the purity and CMake clauses (m-5); ±the mutation set (C-4); +the
  drop counter's window, if taken (m-4).
- **Before the images:** unchanged — the speed-variance reading, and a layout
  release first if that reading attributes the loss to layout.
- **The sitting** stays one sitting, two boots, with the markers as revision 3
  has them.

## 11. Verdict

**PASS WITH CONDITIONS — C-1 to C-6, with m-1 to m-7 — as a recommendation
for Francesco's decision, not a gate-pass.**

- **The decision is endorsed:** the end-of-run step against R0447's end-of-run
  band read with D8.2; the clamp kept binding; the window reported with a
  lead-corrected instrument that can refute the account behind the change; a
  heard pitch wobble in item 5's class, narrowed to the one harm whose
  measured guard A3 removes.
- **The disclosure is complete** and the argument is outcome-independent.
- **Two derivations must be corrected before ratification** — the field length
  (C-1) and the bound's term list (C-2) — and four readings must be
  pre-declared or scoped (C-3 to C-6). None of them overturns the decision;
  all of them are specified above to the letter.
- **Decision 2's recommendation (report-only) should stand,** and is
  strengthened by C-1 and C-2.

---

## Appendix A — The reviewer's arithmetic (described so it can be rebuilt)

Model-grade. Not evidence about silicon.

**A.1 Constants.** `f_cck` = 3,546,895 Hz; tap = f_cck/64 = 55,420.23 pairs/s;
PWM r = 27e6/487 = 55,441.48 pairs/s; nominal step 65,536 × tap/r = 65,510.89;
field = 70,824 CCK = 19.9679 ms; segment = 256/r = 4.6175 ms;
field/segment = 4.32441, frac 0.32441 → jumps 83.05 and 172.95 pairs;
pairs per field = 1,107.05; per-field gain = (41/64)·r·T/65,536 = 0.010822;
decay over 250 fields = 0.0659.

**A.2 The settle's mean lift** (excursion e₀ at the window's first field,
decaying by (1 − g) per field, averaged over N fields): scale, e₀ = 16,
N = 200 → 6.55 units; R-PO, e₀ = 106, N = 1,600 → 6.12 units; R-PO from the
prefill, e₀ ≈ 1 → 0.06 units. Hence m-2.

**A.3 `q_dl`'s quantisation.** Per sample: the tap's floor [0,1); the ring's
`rs_frac` [0,1); `L × 110,883 / 2,000,000` truncating toward zero, (−1,1);
`TXFR_LEN`/8's half-pair [0,0.5]; one in-flight DMA pair [0,1]. A *difference*
of two samples therefore admits ≈ 5 pairs, against the "1 pair" written.

**A.4 R-PO's last-field lead, corrected.** 134,784,170 CCK = 1,903 × 70,824 +
6,098. The partial field produces 6,098/64 = 95.3 pairs and takes ≈ 1.41 ms of
wall time at capacity 1.22. With `final_fill` = 2,110 and a sampled queue of
2,265–2,266 at the last field: 55.44 × (L + 1.41) = 250.8 → L ≈ 3.1 ms,
against the ≈ 3.6 ms the capacity leaves.

**A.5 Sweeps.** 25 `rs_step=` values in the repository's target logs (19
polled, 6 DMA); 21 inside 65,508–65,514; the other four are 65,531 (33
underruns), 65,541, 65,548 and 65,561 (heard crackle). `71,051` appears in the
repository only in `gate2_review_a3_attempt2.md:225,707` and
`0056-audio-dma-delivery.md:1758`; `70,824` appears in `am_timing.h:115`,
ADR-0040 `:415,424` and ADR-0043 `:169`.
