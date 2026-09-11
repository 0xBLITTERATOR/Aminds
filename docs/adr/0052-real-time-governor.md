# ADR-0052 — The Real-Time Governor: pace the model to real Amiga time (own-the-scan-out), double-buffer with a zero-copy flip, elastic audio

- **Status:** **Amendment A1 (R0456, presentation coherency) PROPOSED 2026-09-11; see the end of this document.** **RATIFIED by Francesco 2026-09-08 ("ratifico"); SHIPPED —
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

Own-the-scan-out pairs with **double buffering** to remove the tearing the
single-buffer free-running draw had. The buffer is **presented by a page flip,
not a CPU copy:** allocate a virtual framebuffer of **2× height**, draw the
field into the offscreen half, and present it with the VideoCore **"set virtual
offset" mailbox tag (0x00048009)** — the GPU's scan-out base moves; the ARM
copies nothing. This is what meets the **≤ 0.03× cost mandate**: a CPU
whole-frame copy would be ~1.14 MB/field × 50 Hz ≈ 57 MB/s on Core 0 (well over
budget), and R0440 already proved a DRAM-staging DMA copy is a NET LOSS (bytes
cross DRAM twice). The flip is O(1) — one mailbox message per field.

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
milestone, its trigger is real interlaced software.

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

## Amendment A1 (R0456, PROPOSED 2026-09-11) — continuous-display coherency: clean what is flipped, start every presenting stage from a clean slate

**Status:** PROPOSED (Gate 1 of R0456). A blind Gate 2 review is next.
Ratification is Francesco's.

**Evidence:**
- `releases/R0456_Presentation_Coherency/docs/research_gate0.md` (F-PC1…F-PC7);
- R0449's target session: boot 1 (streaks), boot 3 (the diagnostic,
  clean, photographed), boot 4 (the cost, pending).

**Amends** (a controlled redefinition of a validated Platform Output
behaviour, §24.2 by analogy; ADR-0046's classification rule):
- **D2**, "draw the field into the offscreen half, and present it with …
  (0x00048009)". It gains a coherency step (A1.1) and a clean slate
  (A1.2).
- **R0444's specification §3**, the governor loop: annotated in place, as
  the loop has no flush.
- **ADR-0044 D3**, and the deferral in `am_fb_rpi4.c`'s flush comment
  ("Continuous-display coherency … is the pacing release's decision"):
  annotated in place as decided here.

### A1.1 — The drawn half is cleaned to the PoC before every flip

- **The rule.** In the governor's per-field present
  (`gov_present_and_track`), `am_fb_rpi4_flush` (a `dc cvac` over the
  current back half, 64-byte stride, bracketed by `dsb sy`) runs
  **before** `am_fb_rpi4_flip` presents that half.
- **Why it is needed.** The framebuffer is Normal write-back memory
  (`mmu.c`), and the GPU scans out RAM. Without the clean, pixel lines the
  field re-wrote can stay dirty in the cache, and the screen shows older
  RAM content: G4T-F1, a static screen's worst case. The clean is R0436's
  D4-verified mechanism, and boot 3 verified it on a continuous display
  (F-PC5).
- **What it costs.** One clean of 1.14 MB per field, 17,836 lines
  (F-PC7). The core-time cost is measured, never assumed; the reading
  rule is A1.3.

### A1.2 — Every stage that presents through the governor starts from a clean slate

- **The rule.** Before its first field, each stage that presents through
  the flip (the R0447 scale, R-PO +pacing, the Kickstart stage and any
  later one) zeroes **both** halves and cleans them to the PoC, with a
  new `am_fb_rpi4_clear`. The front half then never shows an earlier
  stage's content.
- **What it fixes.**
  - G4T-F2: R0436's bands in one half, flashing against the other during
    the scale.
  - Columns and rows that a line never reaches keep a defined black. The
    host frame shows them black (the right-edge columns of boot 1).
- **The colour.** Zero, which `g_xrgb_lut` renders as black. This is a
  Platform Output convention (C-PC1): the area outside a line's units is
  the display's, not Denise's.

### A1.3 — The reading, pre-declared

The Gate 4 reading on the target, under D5's own bars:
- the Kickstart hand screen matches the host frame in a photograph;
- no band flashing during the scale;
- R-PO +pacing **capacity ≥ 115 and governor overhead ≤ 0.03×**, read
  against R0449 boot 2's pinned **capacity 127 and overhead 0.02×** on
  the same image family. Validity: `none` flat within ±1 and
  `throttled = 0x0`.
- **If the overhead with the clean exceeds 0.03×,** the clean does not
  ship as the continuous mechanism, and A1.4's alternative (b) becomes
  the next release's decision, with its own measurement.

### A1.4 — Alternatives considered

- **(a) Keep relying on natural eviction** (today). Rejected: it is the
  defect (G4T-F1).
- **(b) Map the framebuffer Normal-NC or write-combining.**
  - It would need no clean. But it needs a third MAIR attribute and a
    page-granular mapping of a run-time-granted 2.3 MB region: `mmu.c`
    has two attributes and 2 MB blocks.
  - Its store cost is unmeasured, and nothing verifies it on the board.
  - Not chosen now. It becomes the decision if A1.3's cost bar fails, or
    if a later presentation measurement asks for it.
- **(c) Clean only the lines a field changed.** Premature: it needs change
  tracking, and the whole-half clean's cost is not yet shown to matter.
- **(d) Draw R0436's bands into both halves.** It fixes the one symptom
  but not the class, which is any stage following any other. Rejected in
  favour of A1.2.

### A1.5 — Consequences

- `src/hal/rpi4/` only:
  - `am_fb_rpi4_clear` (`am_fb_rpi4.c/.h`);
  - the flush call in `gov_present_and_track`;
  - the clear at each presenting stage's start (`main.c`).
- `tools/check_rpi4_boot_image.sh` gains a clause: the flush precedes the
  flip in the present.
- The model and host `verify` are unchanged.
- R0449's Kickstart stage inherits A1 when R0456 merges first. R0449
  freezes only after its image is re-read clean.
- **Register:**
  - C-PC1, the clear colour, with its trigger: a stage that needs a
    border colour instead;
  - A1.4(b) with its trigger (A1.3's bar).

