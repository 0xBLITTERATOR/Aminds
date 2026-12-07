# ADR-0052 — The Real-Time Governor: pace the model to real Amiga time (own-the-scan-out), double-buffer with a zero-copy flip, elastic audio

- **Status:** **Amendment A1 (R0456, presentation coherency) RATIFIED by Francesco 2026-09-11 ("ratifico R0456") and SHIPPED by R0456 (merge `11b69b79`, target-validated the same day: capacity 125 ≥ 115), with A1.7's decisions: the binding bar capacity ≥ 1.15×, the clear only if that bar fails, and C-PC1 black; see the end of this document.** **RATIFIED by Francesco 2026-09-08 ("ratifico"); SHIPPED —
  target-validated 2026-09-09 and merged to main: capacity 117 (≥ 115),
  governor overhead 0.01× (≤ 0.03×), paced 1.00× (37,996 ms for 38,000 ms of
  Amiga time), underruns 0, flip accepted — D5's pre-declared consequence:
  RTF-3 CLOSED.** D4(d)'s second half — the elastic controller's gain — is
  NOT discharged: one sample per field against a measured ~5.2 % (~27
  samples/field) mismatch saturates the ring; tuning is R0447's (this ADR's
  own "tuned as the D4(d) VERIFY"). This is the clean ratified text; the Gate 2
  history (two blind Opus reviews) and the Gate 5 reading are in
  `releases/R0444_Pacing_Governor/docs/adr_history.md`,
  `docs/gate2_review_attempt1.md` and `docs/gate5_reading.md`.
- **Date:** 2026-09-08.
- **Release:** R0444 (Platform Output — pacing). Gate 0 record:
  `releases/R0444_Pacing_Governor/docs/research_gate0.md` — F-PG1…F-PG4.
- **Discharges:** Francesco's mandate of 2026-09-08 — the missing Platform
  Output component; completes the milestone's Platform Output track, closes
  RTF-3 after measurement (against the corrected **1.15×** criterion, §4.5.1),
  and enables Historical Boot.

## Context

Everything shipped is free-running and ungoverned (ADR-0044 D3): the model
produces PAL fields as fast as the host allows (~1.18–2.0× real Amiga time),
single-buffered, tearing on scan-out; audio drains to the PWM as produced. A
real Amiga runs at **exactly** real time. RTF-3's criterion is
`busy + output >= 1.15x` (Francesco, §4.5.1 — the 1.25× in earlier ADRs is
stale); with R0442 shipped, busy + output measured ~1.18× (above 1.15×), so the
governor must pace the machine to real Amiga rate **without** eroding it below
1.15× or costing more than 0.03×. This ADR decides the two deferrals ADR-0044 D3
left to "the pacing release … its measurement decides", now that R0436 (video)
and R0438 (audio) bring-up data exist.

## Decisions

### D1 — Physical clock: OWN-THE-SCAN-OUT, paced to the generic timer (F-PG1, Exec §4.4)

The **model is the time authority.** The governor paces the model to the
AArch64 **generic timer** (R0375 established it at **54,000,000 Hz** on this
board) at the Amiga's own rate: one colour clock is `1/3,546,895 s` (PAL), so
after advancing the model by N CCK the governor waits until the generic timer
has advanced `N / 3,546,895` s (paced per field for efficiency — a PAL field
≈ 20 ms). The HDMI scan-out runs **asynchronously** at whatever mode the
firmware granted; the model does not chase it.

*lock-to-display* (sync the model to HDMI vsync) is **rejected** (alternative A):
it makes the display's refresh (typically 60 Hz) the time authority, forcing a
50/60 field cadence (repeat/drop) that distorts real-time fidelity — the exact
thing RTF-3 measures. Own-the-scan-out keeps the model at exact real Amiga time
regardless of the HDMI mode, which is the §7.3 Historical-Fidelity-first choice
and the only clock under which "runs at real Amiga speed" is literally true.
The generic timer is the right timebase (monotonic, stable, already measured),
not a busy-wait on wall estimates.

### D2 — Double-buffer with a ZERO-COPY flip (F-PG3, under the cost mandate)

*[R0550 (ADR-0058 A3), RATIFIED 2026-11-02 ("R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the width is 672; per-field clean 1,376,256 B; the init clear covers all granted buffers at 672 × 512; the tear residual's extent in rows is unchanged (ADR-0058 A3.D9).]* *[R0579 (ADR-0058 A5), RATIFIED 2026-12-04 ("a: ratifico (Recommended)"): the width is 784; the per-field clean 1,605,632 B (784 x 512 x 4); the init clear covers all granted buffers and is what keeps the columns past period 937 black.]* *[R0581 (ADR-0058 A6.D4), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), AN AMENDMENT, not an annotation: the height is 572 on the tall frame; the per-field clean covers rows 0..567 x pitch on the tall frame (the black rows never), height x pitch on the 512 frames; the init clear covers all granted buffers and is what keeps the black rows and the last line's tail black.]*

*Amended in place 2026-09-12 by ADR-0058 D1/D3 (R0461, ratified): the
framebuffer requested is no longer 912 × 313 but 640 × 512 — the standard
PAL display window, horizontally 1:1 and vertically doubled. Everything
about the flip below is unchanged in KIND: still 2× height virtually
(1,024 rows now), still one mailbox message, still zero copy. Only the
sizes move, and the per-field clean's own figure with them (see A1.1).*
*(Amended in place 2026-09-23 by ADR-0058 Amendment A2, R0488, ratified,
option (b): "vertically doubled" holds with LACE clear; under LACE the 512
rows are a WEAVE, each field's line on one row. And the flip's CADENCE is
amended under LACE: the mailbox message and the clean run once per field
PAIR — the half then holds a woven pair — so "one mailbox message per
field" below, A1's per-field clean and A1.3(ii)'s "150 µs per field" are
per present, and a present is per pair under LACE. Everything about WHAT a
flip presents — A1.1's invariant, the clean before the post — is
unchanged. The tear-freeness this decision buys (below, and M1) is kept:
option (a), which would have traded it, was not chosen.)*

Own-the-scan-out pairs with **double buffering** to remove the tearing the
single-buffer free-running draw had. The buffer is **presented by a page flip,
not a CPU copy:** allocate a virtual framebuffer of **2× height**, draw the
field into the offscreen half, and present it with the VideoCore **"set virtual
offset" mailbox tag (0x00048009)** — the GPU's scan-out base moves; the ARM
copies nothing. This is what meets the **≤ 0.03× cost mandate**: a CPU
whole-frame copy would be ~1.14 MB/field × 50 Hz ≈ 57 MB/s on Core 0 (well over
budget), and R0440 already proved a DRAM-staging DMA copy is a NET LOSS (bytes
cross DRAM twice). The flip is O(1) — one mailbox message per field
(*per present; once per field pair under LACE — ADR-0058 A2, 2026-09-23*).

**Tear at the flip:** to avoid the flip taking effect mid-scan, the governor
issues it in the display's vertical-blank window when that is observable (the
mailbox "test/set" timing, or the SMI/vsync signal — a bring-up VERIFY, D4).
If vblank timing is not cheaply available on the board, the flip is issued at
the field boundary regardless (own-the-scan-out tolerates residual tear by
design, ADR-0044 D3's precedent) — fidelity of TIME is not affected either way;
only tear-freeness is, and that is a refinement, not the acceptance.

**50/60 judder is inherent and named (M1):** presenting 50 Hz PAL fields on a
~60 Hz HDMI scan-out beats at 10 Hz (some fields shown for two refreshes, some
for one) regardless of buffering — double buffering removes tearing, not the
cadence beat. This does NOT affect time fidelity (the §7.3 priority; the model
still advances at exact Amiga time) and is named here so it is not a surprise at
Historical Boot; eliminating it would require lock-to-display, which D1 rejects.
*(2026-09-23, ADR-0058 A2 option (b): laced content is presented at 25 Hz —
60/25 = 2.4 refreshes per presentation, two or three — so its beat is 5 Hz;
the 10 Hz figure is the progressive one.)*

> **[Annotated by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b").]** **One message per field, kept; the unit changes** (ADR-0084 D4, D13, Amends rows 12 and 13): in the flip-core image the flip's unit is a buffer index of the granted count (five or six buffers of 512 rows), posted by core 2 at the display's vertical blank; the lace gating is kept exactly. The picture's latency convention is ADR-0084 D13 (recorded, not judged). Every other image is unchanged.

### D3 — Elastic audio: a slow tracking controller, not a per-sample fixed resample (F-PG2, ANNEX §A.3)

> **Erratum, annotated in place 2026-09-09 (R0447 Gate 0, F-AR3).** The
> "~5 % rate mismatch" below misread R0438's figures: that run was paced TO
> the PWM, so produced − drained = 4,094 is the ring's capacity, not a rate
> difference. The real mismatch under this ADR's governor is **2.10×** — the
> tap produces 55,420 pairs/s at real time (ADR-0046 D2, 3,546,895/64), the
> R0438 PWM configuration (54 MHz / 2 / 1024) drains 26,367 — so in R0444's
> paced run the ring saturated (`final_fill = 4095`) and the ring's
> drop-on-overrun discarded ~52 % of samples. The controller's one-per-field
> correction is adequate only once the DAC clock is matched to the tap, which
> is R0447 (shipped as DIVI 2, range 487 → 55,441 pairs/s, +0.038 % — the
> DIVI 1 / 974 form does not run on the board). **R0447 also replaced this
> D3's one-sample-per-field drop/duplicate with a slowly-varying resample
> ratio** (16.16 step, ±2 % clamp, linear interpolation, set once per field
> from the fill error): boot 3 heard the per-field drop/duplicate as clicks
> (884 in 10 s), and D3's own second option was taken. Its steady-state
> step on the board is 0.9996–1.0001 (`tests/target/07-R0447_target.log`).
> D3's control law (slow, once per field, on the ring fill) is unchanged;
> its actuator is the ratio. See
> `releases/R0447_Audio_Rate_Match/docs/research_gate0.md`.

> **Amended in place 2026-09-11 (R0454, ADR-0056 D6, ratified with D9's
> decision 1; annotated at R0454's Gate 3).** The controller's observable is
> no longer "the ring fill" but **the whole output queue**: the ring fill
> plus the DMA chain's queued fresh segments × 256 plus the current segment's
> remainder (`TXFR_LEN` / 8; 0 in a hold), read by ADR-0056 D6's protocol
> (`CONBLK_AD`, `TXFR_LEN`, `CONBLK_AD` again, retried on a change). The
> target is declared for the first time in an ADR: `TARGET_FILL` = **2,304**
> samples on the whole queue (C-AD1; the code constant 2,048 on the ring plus
> one segment), ≈ 41.6 ms of output latency. The law (`err × 41 / 64`, ±2 %)
> and its gain are unchanged. On the polled fallback the whole queue is the
> ring. Code: `am_audio_rpi4_queue_fill`, `AM_AUDIO_RPI4_TARGET_FILL`.

The model produces audio at the fixed **K=64 CCK tap (ADR-0046 D2)** — one
mixed stereo sample every 64 colour clocks, ≈ 3,546,895/64 ≈ **55.4 kHz** —
now real-time-paced by D1; the PWM consumes at its configured rate (R0438
bring-up: `CM_PWMDIV=0x2000`, and paced ~3 s gave `produced=82422
drained=78328 underruns=0 dropped=0` — stable, ~5% rate mismatch over the
interval). **Caveat (M2):** those R0438 figures were measured with the loop
paced **to the PWM**, a different regime from D1's generic-timer pacing, so
they characterise the drift approximately, not exactly, under the chosen clock;
the actual target fill level and controller gain are tuned as the D4(d) VERIFY. The
governor keeps the ring from drifting to underrun/overrun over long runs with an
**elastic controller:** it targets a ring fill level and makes a **slow
adjustment** to the production/consumption coupling (a small periodic nudge to
how many samples are emitted per field, or a slowly-varying resample ratio),
**not** a per-sample fixed-ratio resample (which would cost a multiply per
sample and risk the mandate). The underrun-hold output policy (ADR-0046 R1)
stays as the safety net. Target fill level and the controller's gain are a
bring-up VERIFY (D4).

### D4 — The bring-up VERIFY items (Francesco's, §34.5)

Settled only on the board: (a) the "set virtual offset" flip actually pages the
scan-out (and whether the granted geometry allows a 2× virtual height); (b)
whether vblank timing is cheaply observable for a tear-free flip, or the flip is
field-boundary-issued with residual tear; (c) the paced field rate lands on real
Amiga time (the R0375 line-interval check, now with pacing on, must still read
~2 s/line at the Amiga rate); (d) the elastic controller holds `underruns=0`
over a long (minutes) run without the ring drifting.

### D5 — Pre-declared target acceptance, cost mandate, failure branch (Francesco's)

**How the metric is measured (the coherent definition — B1).** "N× real time"
is `guest_time / wall_time`. A governor that is DOING its job throttles the
machine to real time, so a *running paced* machine reads **≈ 1.0× by design —
that is success, not failure.** The acceptance therefore is NOT the throttled
throughput; it is the machine's residual **capacity** with the governor's full
code path active (wait-target computation, the page flip, the elastic resampler)
but **EVERY real-time-synchronising idle-wait EXCLUDED** from the timing — not
only the throttle-wait, but also the vblank-alignment wait for a tear-free flip
(D2/D4b) and any audio-ring backpressure. Only COMPUTE cost is counted (the
wait-target arithmetic, the flip's compute + mailbox round-trip, the resampler
math); for the measurement the ring's overrun policy is **drop (non-blocking)**
so the producer never blocks on a full ring (N1). Leaving any device-imposed
wait in would pace the capacity number to the display refresh or the DAC rate
instead of to compute capacity — and with the slack effectively zero (below)
that contamination would flip the go/no-go. That capacity is what tells us the
governor's own overhead is small enough to hold real time with margin.

- **Acceptance:** with the governor code active and the throttle-wait excluded,
  **capacity ≥ 1.15×** — i.e. after the governor's own cost the machine still
  runs ≥ 15% faster than real Amiga time, so it can hold real time with margin.
- **Cost mandate:** the governor's own overhead **≤ 0.03×**, measured as
  (busy+output) − (capacity with the governor code active, throttle-wait
  excluded), on the R-PO stage. This includes the per-field mailbox flip
  round-trip and the elastic-resampler work (C2 — a measurement, not the "O(1)"
  assumption; F-PG3 / R0440's precedent that a present's cost must be measured).
  Acceptance and cost are the SAME statement: overhead ≤ 0.03× ⇔ capacity
  ≥ 1.15×.
- **Baseline (pinned, C1):** busy + output = **1.18×** (R0442 shipped, target
  Boot 1, 2026-09-08). **The slack is effectively ZERO** — 1.18 − 0.03 = 1.15 —
  so this go/no-go is tight; Francesco reads the closure decision knowing that.
- **Average vs worst case (C3):** capacity ≥ 1.15× is an AVERAGE-headroom
  necessary condition; it does NOT prove every field fits its ~20 ms budget
  under worst-case load (a late field → audio underrun or a dropped/repeated
  video field). The uniform busy guest cannot exercise worst case; this is
  recorded as a residual (owner: Platform Output track; trigger: real software /
  Historical Boot) — D5 does not claim tear/underrun-free real time under
  worst-case load from the busy-guest average alone.
- **Failure branch:** capacity `< 1.15×` OR governor overhead `> 0.03×` → **not
  shipped**, the precedent recorded/measured, and **governor optimization comes
  before any other lever** (dirty-line skipping and Q-DN-COST stay RESERVED).
- **On success:** RTF-3 **CLOSES**; **Historical Boot opens** as the next
  milestone.

### D6 — Bounds

`src/hal/rpi4/` (the governor/pacing loop; the double-buffer allocation and the
set-virtual-offset flip in the framebuffer module; the elastic audio controller
in the audio path; the R-PO/bring-up stage measuring busy+output+pacing and the
governor cost), and the bring-up `main.c` loop. **No change to `src/machine/`,
the Display Representation, the sink boundary, the shipped draw path (R0442
colour LUT), the collision LUT (R0443), or the audio tap/mix (R0438) — pacing
CONSUMES their output, it does not change it.** No new Amiga hardware behaviour;
the governor is a Platform Output presentation policy (§21.4). `sizeof(am_machine_t)`
unchanged (the governor lives in the HAL, not the model).

**Interlace field-to-rows hand-off (C4) — explicitly RE-DEFERRED to Historical
Boot.** ADR-0044 D1/D5 assigned "the interlace field alternation reaches
framebuffer rows in the pacing release." This ADR does NOT take it: pacing is
about TIME, and the interlace row mapping (and any `on_frame` signature
extension it would need) is a display-geometry decision best made with real
interlaced software, which arrives at Historical Boot. Re-deferring it is why
D6's "no change to the sink boundary" holds — the boundary is untouched here.
Recorded, not silently dropped (§7.2): its owner is the Historical Boot
milestone, its trigger is real interlaced software. **C4 CLOSED 2026-09-23:**
the trigger fired with Capricorn One's interlaced pictures (R-VID1), the
hand-off is ADR-0058 Amendment A2 (R0488) — the parity through
`am_fb_rpi4_set_field`, the flip once per field pair under LACE, this
ADR's A1.1 intact — validated on the board 2026-09-23.

*Amended in place 2026-09-12 by ADR-0058 D3 (R0461, ratified), on two
counts. **(a) The owner moved.** The Historical Boot milestone CLOSED on
2026-09-12 with this item still open, so it would have had no owner at
all; it passes to Platform Output, the milestone that now holds display
geometry, with its trigger unchanged (real interlaced software).
**(b) The decision it must make is now narrower and better posed.**
R0461 draws each window line to TWO rows, so an interlaced pair has a
natural home: the two fields' lines interleave into the rows the
progressive case duplicates — 640 × 512 is already the interlaced
window's own size, and the hand-off becomes "write odd rows from the
odd field" rather than "choose a vertical scale". That is a
consequence, not a decision: R0461 takes no interlace rows either.*

> *Reconciled in place by ADR-0058 Amendment A2 (R0488, PROPOSED
> 2026-09-22): "odd rows" here counts the picture's lines from 1, so the
> odd field's lines 1, 3, 5 … land on 0-based framebuffer rows 0, 2, 4 … —
> A2.D1's parity 0. The two texts agree; the bases differ.*

## Alternatives considered and rejected

- **(A) lock-to-display** (HDMI vsync is the time authority): distorts real-time
  fidelity via a 50/60 cadence; rejected (D1).
- **(B) Single-buffer + governor** (pace but keep tearing): cheaper than double
  buffering, but the milestone's point is a clean real-time presentation and the
  zero-copy flip is already within the cost mandate; double buffering is kept.
  Recorded as the fallback if the flip proves unavailable on the board (D4).
- **(C) CPU whole-frame copy present** (the naive double buffer): ~57 MB/s on
  Core 0, over the cost mandate; rejected in favour of the zero-copy flip (D2).
- **(D) Per-sample fixed-ratio audio resample:** a multiply per sample, risks
  the mandate and has no fidelity benefit over the elastic controller; rejected
  (D3).
- **(E) DMA-staged present** (R0440's technique for the flip): R0440 measured it
  a net loss; the page-flip needs no copy at all. Rejected.

## Consequences

- The virtual machine presents at real Amiga rate; RTF-3 becomes measurable
  with pacing on and, if `busy+output+pacing >= 1.15x`, CLOSES.
- The framebuffer becomes double-buffered (2× virtual height) with a zero-copy
  flip; ADR-0044 D3's buffer deferral is resolved (double-buffered, own-the-
  scan-out, flip present).
- Audio gains an elastic controller keeping the ring stable over long runs; the
  underrun-hold policy (ADR-0046) is unchanged beneath it.
- On success, **Historical Boot opens** (Kickstart 1.3 at real rate).

## Future implications

- If pacing erodes below 1.15× or the flip/controller exceed the cost mandate,
  the failure branch fires: governor optimization first, and the reserved levers
  (dirty-line skipping, Q-DN-COST) stay closed until Historical Boot or real
  software drops below 1.15×.
- Historical Boot inherits a paced, double-buffered, elastic-audio platform.
- The governor lives entirely in `src/hal/rpi4/` (no board-agnostic interface),
  which is scope-appropriate under the Pi4-only Roadmap (§12). When a second
  ARM64 board opens, the board-agnostic pacing POLICY (own-the-scan-out, the
  Amiga-rate wait target, the elastic controller) will need separating from the
  board-specific PRESENT (the VideoCore virtual-offset flip, the PWM) — a
  §14.4 refactor for that future milestone, not owed now (N4).

---

## Amendment A1 (R0456, RATIFIED 2026-09-11) — continuous-display coherency: the flip presents only what is in RAM, and every presenting stage starts from a clean slate

**Status:** **RATIFIED by Francesco in writing, 2026-09-11 ("ratifico R0456"),** revision 4, with A1.7's decisions: (1) the binding bar, capacity ≥ 1.15×; (2) the clear only, if that bar fails; (3) C-PC1, black. **Target-validated 2026-09-11** (boot 1 clean on screen; boot 2 capacity 125 ≥ 115, valid) and **SHIPPED by R0456** (merge `11b69b79`). This is the clean ratified text; the Gate 2 history (three blind Opus reviews), the ratification and the target reading are in `releases/R0456_Presentation_Coherency/docs/adr_history.md`.

**Ground truth:**
- **The Arm side** (the cache clean by VA to the Point of Coherency, and
  `dsb` ordering): the Arm Architecture Reference Manual (DDI 0487),
  Manifest §4.3.1 as amended 2026-08-25, cited by `mmu.c:5-8`. It is
  inherited, not re-swept, exactly as R0440's Gate 0 did.
- **The 64-byte stride** is R0436's code, verified on this board
  (`am_fb_rpi4.c`'s flush). Gate 3 derives it from `CTR_EL0.DminLine` at
  init, per the same manual, so the constant is not a magic number.
- **What the datasheet states** (§1.2.3, R0440's stored extract):
  - "The VideoCore section of the RAM is mapped in from 0x0_4000_0000
    downwards";
  - "The bus addresses for RAM are set up to map onto the uncached bus
    address range on the VideoCore".
- **What it does not state:** that the scan-out ignores the ARM caches.
  That remains an **inference verified on the board twice** (R0436's
  F-TGT2; R0449 boot 3).
- **The firmware's buffer.** The framebuffer is where the firmware
  allocates it:
  - `0x3E9C0000` for the 2×-height allocation (first captured in
    `releases/R0444_Pacing_Governor/tests/target/01-R0444_target.log:22`,
    and in every capture since);
  - R0436's single-height allocation read `0x3EADD000`
    (`validation_report.md:81`).

  The bus word returned is `0xFE9C0000`, inside what the datasheet calls
  "the 1G uncached range C000_0000->ffff_ffff" (chapter 4, Table 62,
  `ENABLE`'s PAGE and PAGELITE fields, R0440's stored extract).
  - This is a dependency: a register row (A1.6), with an init check that
    the alias bits read `0b11` (bus address >> 30 = 3), so it holds by
    construction.
  - **If the check fails,** `am_fb_rpi4_init` prints the returned word and
    fails. The stage then prints its own init failure and presents
    nothing: no stale-cache presentation can ship silently.

**Evidence:**
- `releases/R0456_Presentation_Coherency/docs/research_gate0.md`;
- R0449's session: boot 1 (the streaks), boot 3 (clean, photographed),
  boot 4 (the cost, pending);
- R0436's `tests/host/validation_report.md` F-TGT2.

**Amends** (a controlled redefinition of validated Platform Output
behaviour, §24.2 by analogy; ADR-0046's classification rule). Each item is
annotated in place at Gate 3.
1. **D2's present.** "present it with … (0x00048009)" now means: the flip
   cleans the half it presents, then posts the mailbox message (A1.1).
   **D2's "The flip is O(1)" no longer holds.** The present includes one
   clean of 1,141,824 bytes, 17,841 cache lines at 64 bytes per field
   (*per present; under LACE one present per field pair — ADR-0058 A2*).
   *(2026-09-12, ADR-0058: 1,310,720 bytes, 20,480 lines, under the
   640 × 512 window. The statement's substance — the present is not
   O(1) — is unchanged.)*
   Its cost is measured (A1.3).
2. **D5's equivalence** ("overhead ≤ 0.03× ⇔ capacity ≥ 1.15×"). It held
   at D5's pinned 1.18× baseline. At today's 1.29× (R0449 boot 2) the two
   bars differ, so A1.3 states which binds. That choice is Francesco's
   (A1.7).
3. **R0444's specification §3** (the loop, which has no flush), and **R0444's
   Gate 5 reading.** Its "the double-buffered path presents coherently"
   rested on the bands stage, which flushes. It is annotated as not
   covering a continuous display.
4. **`am_fb_rpi4.c`'s flush comment.** Its "Continuous-display coherency …
   is the pacing release's decision" is now decided here. **R0436's F-TGT2**
   gave this decision to the pacing release, with the trigger "the first
   release that updates the display every field". The trigger fired at
   R0444 and was missed because the item never reached the live register.
   A1.6 records it.
5. **The printed rule in `main.c`'s R-PO +pacing stage** ("PRE-DECLARED
   (D5): capacity >=115 (1.15x) <=> overhead <=3 (0.03x)") is re-worded to
   A1.3's rule.

(ADR-0044 is **not** amended: it has no coherency text. Revision 1 named
it wrongly.)

### A1.1 — The flip presents only what is in RAM

*[R0550 (ADR-0058 A3), RATIFIED 2026-11-02 ("R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the width is 672; per-field clean 1,376,256 B (ADR-0058 A3.D4).]* *[R0579 (ADR-0058 A5), RATIFIED 2026-12-04 ("a: ratifico (Recommended)"): the width is 784; per-field clean 1,605,632 B (ADR-0058 A5.D4).]* *[R0581 (ADR-0058 A6.D4), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), AN AMENDMENT, not an annotation: the height is 572 on the tall frame; the per-field clean covers rows 0..567 x pitch on the tall frame (the black rows never), height x pitch on the 512 frames; the init clear covers all granted buffers and is what keeps the black rows and the last line's tail black.]*

- **`am_fb_rpi4_flip(fb, parity)` itself cleans, first, before any early
  return.** Keyed on its **`parity` argument**, never on
  `fb->back_parity`, it cleans:
  - the `parity` half when double-buffered;
  - **the one buffer in the single-buffer fallback**, where it then skips
    only the mailbox (the fallback printed as "SINGLE-BUFFER FALLBACK").

  Then `dsb sy`, then the mailbox message (`mbox_call` adds its own
  barrier). Every caller is correct by construction.
- **The range and its traffic.** The clean walks 1,141,824 bytes, 17,841
  lines. *(Amended in place 2026-09-12 by ADR-0058 D1/D3, R0461,
  ratified: with the 640 × 512 window presented instead of 912 × 313,
  the half is 1,310,720 bytes, 20,480 cache lines — 1.15× the figure
  above. The code computes it from `height × pitch` and needed no
  change; the NUMBER stated here did. ADR-0058 D4's cost table reads
  this row.)* Only dirty lines still cached are written back, which is no new
  DRAM traffic over lazy eviction, only made synchronous.
- **Cleaning only the presented half is sufficient.** The other half was
  cleaned when it was last presented, and during a paced run nothing
  writes the half on screen. One exception is bounded:
  - the first field after a `gov_prime` that started on the half already
    on screen;
  - Gate 3 removes it: the driver records the last flipped parity, and
    `gov_prime` starts on the other half.
  - `am_fb_rpi4_init` sets the virtual offset to 0 and re-sets the
    recorded parity to 0 to match, so the record survives every re-init.
- **Audio during the clean.** Every 1,024 lines (64 KiB, 18 calls per
  field — *per present; per field pair under LACE, ADR-0058 A2*) the clean
  calls the framebuffer driver's existing wait hook,
  which the HAL sets to the audio drain (R0447).
  - ADR-0046 D5's 144 µs rule is **designed to hold**. That one 64 KiB
    clean of dirty lines takes under 144 µs is **read** on the target by
    A1.3's audio reading, not assumed.
  - The FIFO is 64 words ≈ 577 µs (R0454's Gate 2 finding, unratified):
    a margin, not the rule.
- **Why the clean is needed.** Without it, lines re-written every field
  can stay dirty in the cache and the GPU shows older RAM (G4T-F1, a
  static screen's worst case). R0436's verified mechanism is extended
  from a one-shot to every present.

> **[Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b").]** **A1.1's start rule and its invariant are replaced in the started mode** (ADR-0084 A-Q1 (xl), Amends row 12; changes a rule he ratified at R0456): "the back buffer starts on the half other than the one last flipped" (`gov_prime`) and the invariant `back_parity == last_flip_parity ^ 1` (`main.c:1901-1906`) give way, when the flip core is started, to "**D is none of busy, reserved, closing**" (ADR-0084 D4.3, SPEC 3.3). The clean before the post, A1.1's other clauses and the not-started path (R0543's immediate flip) are unchanged.

### A1.2 — Every presenting stage starts from a clean slate, by construction

> **[Annotated by ADR-0084 Amendment A-4 (R0582), RATIFIED by Francesco 2026-12-07 ("a: ratifico (Recommended)"); the late-field rule L1 ("L1: parte appena pulito"); placed 2026-12-07 at R0582's Gate 3.]** (A-4.6 row 11) The contract is kept (nothing the display reads is dirty in a cache when the post happens); in the flip-core images the cleaner moves to core 2, which cleans the published buffer after its publication and before its post. The text above is not removed.

*[R0550 (ADR-0058 A3), RATIFIED 2026-11-02 ("R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the init clear covers all granted buffers at 672 × 512.]* *[R0579 (ADR-0058 A5), RATIFIED 2026-12-04 ("a: ratifico (Recommended)"): the init clear covers all granted buffers at 784 x 512 and is what keeps the columns past period 937 black (ADR-0058 A5.D3).]* *[R0581 (ADR-0058 A6.D4), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), AN AMENDMENT, not an annotation: the height is 572 on the tall frame; the per-field clean covers rows 0..567 x pitch on the tall frame (the black rows never), height x pitch on the 512 frames; the init clear covers all granted buffers and is what keeps the black rows and the last line's tail black.]*

- **`am_fb_rpi4_init`**, which every stage calls before it draws, zeroes
  and cleans **the whole allocation**: both halves when double-buffered,
  the one buffer in the single-buffer fallback. *(Amended in place
  2026-09-12 by ADR-0058 D1/D3, R0461, ratified: "the whole allocation"
  is now 640 × 1,024 rather than 912 × 626 — 2,621,440 bytes. The code
  derives it and did not change; the extent stated here did. The second
  bullet below is what makes the crop safe: under a grant SHORTER than
  the window the sink drops the rows it cannot reach, and they stay the
  defined black this clear leaves.)* It does so after the
  firmware grants the buffer, and calls the wait hook every 1,024 lines.
  - No stage can present another stage's pixels.
  - Rows and columns that a line never reaches stay a defined black.
  - The R0436 bands stage then draws and flushes as today. It never
    flips, so its explicit flush stays its only clean.
  - The clear runs the wait hook against the previous stage's audio
    state, because framebuffer init precedes audio init. That is harmless,
    since every reading resets its counters first, and it is recorded as
    a new init-to-drain path. In the R0436 stage the hook is still NULL.
- **This fixes G4T-F2** (the bands flashing during the scale), and it holds
  for any later stage without a per-stage call. That answers the review's
  "by construction".
- **The colour:** zero, black (C-PC1, a Platform Output convention). The
  area outside the model's line output is the display's, not Denise's.

### A1.3 — The reading, pre-declared (before boot 4 is read)

- **Validity:** `none` flat within ±1, and `throttled = 0x0`. The
  comparison is valid only if every `[run]`/`[pacing run]` line shows the
  same steps and CCK as boot 2 (26,885,971 / 134,784,170): the guest
  workload must be identical (the measurement-discipline rule).
- **The baseline, pinned:** R0449 boot 2, image `kernel8-r0449-main-rpo.img`
  (530,640 B, sha256 `d2f08964…`, main `fb2f4d26`'s default image):
  - busy+output 129, capacity 127, overhead 0.02×;
  - `+lut+audio` 128, `none` 137 ×4.
- **The bars.** **Francesco fixed the binding bar on 2026-09-11, before
  boot 4 was read: "Fissiamo la soglia a 1.15x". That is (i).**
  - The overhead is reported, not binding.
  - (ii) is kept below as the option he did not choose.

  The options as they were offered:
  - **(i) Capacity ≥ 115, binding.** This is RTF-3's fidelity floor, the
    purpose of D5.
  - **(ii) Overhead ≤ 0.03×, binding as well.** At boot 2's figures that
    leaves ≈ 0.01×, about 150 µs per field (*per present; under LACE the
    clean runs once per field pair — ADR-0058 A2*), for the clean. It is read at
    the printed line: the ratio is an integer, so ±1 is ±0.01×, and 0.03×
    passes while 0.04× fails.
- **The clean's own share is attributed within one image, never across
  images.** LTO re-lays out the CPU code between images: the diagnostic
  `b8738ce7` rebuilt against `fb2f4d26` showed it, and R0452 measured
  −0.7 … −2.2 % on the host (host figures; the A72 reading was flat). The
  share is the in-session overhead delta, (busy+output − capacity) −
  0.02×.
  - Valid only if that image's `none` is within ±1 of 137 and its
    busy+output within ±1 of 129.
  - Otherwise the share is "not attributable", and the binding bar alone
    decides.
- **Audio on a drawing stage:**
  - in the Kickstart stage, `fifo_empty_drains` does not increase from the
    t=15 s line on (R0449's acceptance 7);
  - on the R-PO paced run, **`fifo_empty_drains` = 0 and
    `max_drain_gap_us` < 144**, both printed, counted from 1 s into the
    run. **Today the instrument is not re-armed there.** `g_gapo_armed` is
    reset only before the scale (`main.c`) and in R0449's `ks_on_start`,
    so after the scale it stays set, and `gov_arm_instrument` does nothing
    in the R-PO paced run. At Gate 3 the R-PO paced run clears
    `g_gapo_armed` before it starts, and the print is added.
- **On screen:**
  - the bands stage shows eight steady bands, until the scale's init
    clears them (about R0438's 3 s tone later);
  - the scale shows **black**, steady;
  - the Kickstart stage matches the host frame (photograph).

  Not assessed:
  - R-PO's non-presenting draws, including +pacing's busy+output run,
    which still show natural-eviction streaks by design;
  - the host frame's black right-edge columns, which a photograph cannot
    tell from the TV's surround.
- **The captures, in order.** Boot 4 (the diagnostic `b8738ce7`, which
  cleans at the call site: the same clean) goes first if Francesco runs it
  in this session. Its in-session overhead delta is a **preliminary**
  dimensioning figure, measured before any other capture (his rule:
  dimensioning captures first). The binding reading is R0456's own R-PO
  image, in the next session.
- **If the binding bar fails:**
  - R0456 ships **the clear only** (A1.2), which fixes G4T-F2 at a
    one-time cost per stage;
  - the per-field clean goes to A1.4(b) as the next release's decision;
  - R0449's freeze waits for it, since a clean screen is Francesco's rule.

### A1.4 — Alternatives considered

- **(a) Rely on natural eviction** (today). Rejected: it is the defect.
- **(b) Map the framebuffer Normal-NC or write-combining.**
  - The framebuffer lies inside `mmu.c`'s first 1 GiB Normal block
    (`g_level1[0]`, `mmu.c:108-111`).
  - An NC mapping needs a third MAIR attribute and that block split into a
    level-2 table, whose 2 MiB entries covering the 2.3 MB buffer become
    NC. The buffer's address is granted by the firmware at run time,
    after the MMU is on, so the split means editing live translation
    tables (break-before-make, TLB maintenance).
  - The store cost through an NC path is unmeasured.
  - The 2 MiB entries covering the buffer are safe to make NC only if
    they hold nothing else the ARM uses. The buffer lies in "the
    VideoCore section of the RAM", mapped from `0x0_4000_0000` downwards
    (§1.2.3), and its extent is given by "Get VC memory" (0x00010006).
  - The type is Normal Non-cacheable. "Write-combining" is not an AArch64
    memory type.
  - Not chosen now. It is the next decision if A1.3's binding bar fails,
    or if a later R-PO reading shows the clean's attributed share above
    0.02×.
- **(c) Clean each row as it is drawn**, in `fb_on_line`. It spreads the
  cost, but it is not chosen:
  - it lives in the sink's draw path, which changes the pinned R-PO
    `+fb`/`+lut` figures (D6 bounds that path as unchanged);
  - it cleans in the non-presenting R-PO stages too;
  - its cost is unmeasured.

  R0440 measured its DMA line-copy path, as a whole, as a regression.
  ADR-0048 names a per-line clean only as a likely cause ("analysis, not
  measured"), confounded with the engine re-reading a staging buffer, so
  that is no measurement of (c).
- **(d) Clean only the lines a field changed.** It needs change tracking.
  Premature.
- **(e) Draw R0436's bands into both halves.** It fixes one symptom, not
  the class. Rejected in favour of A1.2.
- **(f) A call-site flush in the governor** (revision 1). It is correct,
  but every future presenter must remember it. Replaced by A1.1's
  driver-level form.

### A1.5 — Consequences

- `src/hal/rpi4/` only:
  - `am_fb_rpi4_flip` gains the clean;
  - `am_fb_rpi4_init` gains the clear;
  - the flush loop calls the wait hook every 1,024 lines;
  - the stride comes from `CTR_EL0`;
  - `main.c`'s printed D5 rule is re-worded.
- `tools/check_rpi4_boot_image.sh` gains a **source-level** clause, since
  LTO inlines the function: `am_fb_rpi4_flip`'s body cleans before its
  single-buffer early return and before it posts. A mutation pair must
  each FAIL the clause: the clean removed, and the clean placed after the
  mailbox post or after the fallback return.
- The header comments of `am_fb_rpi4_flip` ("ZERO-COPY … O(1)",
  `am_fb_rpi4.c` and `.h`) and of `am_fb_rpi4_flush` (`.h`) change with
  A1.1.
- Host `verify` recompiles `am_fb_rpi4.c` (`test_colour_lut`, under
  `-Werror`), so that file must stay clean.
- **G4T-F2 is the first visual evidence that the flip pages the
  scan-out** (D4(a)). `yoff=0` could not show it: the firmware says the
  read-back "may be the previous offset or 0 for unsupported".
- The model is unchanged, and host `verify`'s content is unchanged (it
  recompiles `am_fb_rpi4.c`, see above).
- **The session plan** (the next target session, one sitting):
  1. R0449's Kickstart stage with R0456, a local image built from R0449's
     branch plus R0456 (never pushed, L1-d): the photograph and the
     audio counters;
  2. main plus R0456's R-PO image: A1.3's reading.
- R0449 freezes after its Kickstart image is re-read clean.

### A1.6 — Register entries (Gate 5)

*[R0550 (ADR-0058 A3), RATIFIED 2026-11-02 ("R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the tear residual's extent in rows is unchanged (ADR-0058 A3.D9).]* *[R0579 (ADR-0058 A5), RATIFIED 2026-12-04 ("a: ratifico (Recommended)"): the tear residual's extent in rows is unchanged (lines 44..299; the tail of line 299 is written by row 300 into the same buffer, ADR-0058 A5.D2).]* *[R0581 (ADR-0058 A6.D4), RATIFIED 2026-12-06 ("a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), AN AMENDMENT, not an annotation: on the tall frame the tear residual's extent in rows is lines 29..312 (rows 0..567); the per-field clean covers rows 0..567 x pitch, height x pitch on the 512 frames.]*

- **C-PC1**, the clear colour (black). Trigger: a stage that needs a
  border colour instead. Owner: Platform Output.
- **A1.4(b)**, the NC mapping. Trigger: A1.3's binding bar failing, or a
  later R-PO reading showing the clean's attributed share above 0.02×
  (A1.4(b)). Owner: Platform Output.
- **R0453's release document cites §28.3 for a Platform Output behaviour
  change** (frozen, so recorded here and not edited). §28.3's literal
  criteria there were "new acceptance tests"; the behaviour clause
  applies by analogy.
- **The scan-out-reads-RAM dependency** (an inference, twice verified).
  Its observable is the raw allocate word, printed every boot (`[R0436]
  D4: … base=`), and the init check on the alias bits. Trigger: that
  check failing, a changed allocate word, or a streak reappearing. Owner:
  Platform Output.
- **The step-granular field boundary.** A model step can cross the frame
  boundary, putting rows of the next field into the half about to be
  presented before the flip. It pre-exists this amendment.
  - In steady state (`max_step_cck` = 97, under a 227-CCK line) it is at
    most a one-line tear.
  - A G3-F1 step of 68,241 CCK (R0449 boot 1) can carry about 300 rows.
    *(Amended in place 2026-09-12 by ADR-0058 D3, R0461, ratified: rows
    DOUBLE, because each window line is drawn to two of them — the
    steady-state case is a two-row tear, and this one about 600 rows.
    Its extent in MACHINE LINES, which is what the residual is really
    about, is unchanged; only the row count the eye sees doubles. The
    window crop also removes the border rows from the tear's reach.)*
    *(2026-09-23, ADR-0058 A2: under LACE a line is ONE row, so the tear's
    extent in rows equals its extent in machine lines there — the doubling
    is the LACE-clear case.)*
    It likely went unseen because that phase's screens are uniform.
    *(R0458, ADR-0027 A1, shipped 2026-09-11: that step was CC-18's; the
    Kickstart boot's longest is now 248 CCK, about 1.1 lines, so this
    case dissolves for it. The one-line steady-state case remains.)*
  - Trigger: a tear observed at the frame boundary, or G3-F1's own rows
    (the model-step and DMA-delivery owners) changing the step length.
    Owner: Platform Output, with G3-F1's owner.
- **The polled-delivery row's trigger fires here** ("the first stage or
  driver that adds a core wait": the clean). It is dispositioned by
  A1.1's hook every 1,024 lines and A1.3's audio reading. The durable
  form remains R0454's DMA delivery.
- **The process lesson.** R0436's F-TGT2 carried an owner and a trigger in
  a validation report that never reached the live register. That is why
  the trigger was missed at R0444. The row records it as closed, and the
  practice is noted: every owner and trigger goes into the register when
  written.

### A1.7 — Francesco's decisions

1. **The binding cost bar: DECIDED 2026-09-11 by Francesco** ("Fissiamo la
   soglia a 1.15x"), before any cost reading: (i), capacity ≥ 115 alone,
   with the overhead reported. The same reading of D5 applies to R0454's
   ADR-0056 D8.6, which already reads capacity.
2. **What ships if the binding bar fails:** the clear only (recommended).
3. **C-PC1:** black for everything outside the model's output.
4. **Ratification of the amendment.**


---

## Amendment A2 (R-PERF2) — the governor bounds its lag instead of repaying it

> **REFUSED by Francesco, 2026-09-29** — *"non ratifico, respingo tutte le ADR
> e le ultime due release"*, withdrawing the ratification he had given on
> 2026-09-24. **A2 is NOT ratified. NO CODE WAS EVER WRITTEN against it**, so
> nothing has to be undone: R0501, opened for it, is abandoned. A2.5's
> alternative **(A) Leave it** — *"the demo still runs; the stutter is the
> board's honest limit"* — is what the machine does today, and the measurement
> that motivated the amendment stays in R-PERF2 either way.
>
> *(The text below is retained as the proposal that was put and refused.)*
> It was proposed three days and the same evening the board produced its
> clearest evidence yet: on `r0498-bench` the lead accumulated to **−1.34 s**
> across the demo's heavy phase and was repaid at `ratio` **118 / 113**
> (`releases/R0498_Audio_Output_Filter/docs/board_sitting_2026-09-24/reading.md`).
>
> **ONE THING THE RATIFICATION DOES NOT SETTLE, and which A2 itself forbids
> settling in code.** A2.6 asks Francesco to ratify two things — *that* the
> governor abandons lost time, **and what the bound is** — and A2.4 decision 2
> requires the number to be named here rather than invented in an
> implementation (§7.2). This text names only a range: one field (19,967 µs) as
> "the smallest defensible value", with "a small multiple defensible too".
> **The bound is therefore carried as ONE FIELD, and the reason is a
> consistency argument rather than a preference: ADR-0059 Amendment A3
> decision 4 — ratified in the same message — already makes one field the
> re-anchor threshold for a storage stop, and the constant
> `AM_KS_FIELD_US = 19967u` already exists in `src/hal/rpi4/main.c`.** Using
> the same threshold for the governor's lag leaves the system one named number
> with one documented reason instead of two. **If Francesco wants a multiple,
> it is one constant and this paragraph.**

### A2.1 — The measurement

Francesco ran a real demo (Capricorn One) to completion on the board and
reported: *"Ci sono momenti in cui l'audio ed il video scattano, la demo non è
fluida."* The capture shows two distinct things:

| t (s) | 185 | 190 | 195 | 205 | 255 | 260–285 | 295 | 315–500 |
|---|---|---|---|---|---|---|---|---|
| `ratio` | 97 | **88** | **87** | 89 | 107 | **114** | 100 | 96–97 |

**(a) The board cannot hold this workload at real time.** `ratio` falls to
**0.87×**. That is a limit, not a defect: `dsk_overflows=0`,
`dsk_underruns=0`, `fifo_empty_drains=0`, `throttled=0x00000000` throughout,
and the demo ran to the end. R-PERF1 predicted it in terms, before the
measurement existed.

**(b) It then sprints to 1.14× to repay the debt.** That is a defect.

### A2.2 — Why (b) happens

`gov_deadline` returns an **absolute** deadline, `t0 + (cck_now - cck0) · freq /
CCK_HZ`, and the throttle's wait (`main.c:1106`) has **no bound on how far
behind it may be**. Once the machine falls behind, every later deadline is
already in the past, the wait breaks on its first iteration, and the loop runs
flat out until machine time catches wall time.

**This is the same shape as the defect R0475's Gate 4 found**, one level up:
there a reset rewound machine time and unmoored the anchor; here an overload
does it. The anchor is absolute in both, and nothing bounds the recovery.

### A2.3 — Why it is wrong on this project's own terms

**A real Amiga is at 1.0× always.** It never loses time, so it never has any to
repay, and it therefore never sprints. Our catch-up is an artefact of holding an
absolute anchor across an overload the hardware cannot have.

And it is **perceptually the worse of the two options**: a steady 0.87× is a
machine running slightly slow; 0.87× followed by 1.14× is a machine lurching,
with the audio pitch swinging under the elastic controller as it goes.

### A2.4 — The proposed decision

1. **The governor bounds its lag.** When the throttle finds `now - deadline`
   greater than a bounded lag, it **re-anchors with `gov_prime()`** instead of
   racing — abandoning the accumulated deficit rather than repaying it.
2. **The bound is a decision, not a constant to be invented.** One field
   (19.967 ms) is the smallest defensible value; a small multiple is defensible
   too. **It is named in this amendment rather than chosen in code**, because a
   number that appears only in an implementation is exactly what §7.2 forbids.
3. **Re-anchoring is the house mechanism already**, used by ADR-0059 D3's stop,
   R0475's reset and R0479's swap. This adds a fourth caller, not a new concept.
4. **The discarded time is DISCLOSED, not silent.** Each re-anchor is counted
   and the count reaches the status line, so a capture shows how often the
   board failed to keep up. A governor that silently dropped time would make
   `ratio=100` mean two different things.

### A2.5 — Alternatives (§7.5)

- **(A) Leave it.** The demo still runs; the stutter is the board's honest
  limit. Rejected as the default because half the stutter is ours, not the
  board's — but it is a legitimate choice and costs nothing.
- **(B) Make the machine faster** so it never falls behind. Not an alternative
  to this: it raises the threshold at which the lurch appears without removing
  it, and R-PERF1 already owns the performance question.
- **(C) Let the elastic audio controller absorb it.** Rejected: its reach is
  ±2 % and the swing measured here is ±14 %, so it cannot, and asking it to
  would put a display problem into an audio instrument.

### A2.6 — What Francesco is asked to ratify

**That the governor abandons lost time rather than repaying it**, and **what the
bound is**. If he prefers alternative (A), the measurement stands in R-PERF1 and
this amendment is withdrawn rather than left open.
