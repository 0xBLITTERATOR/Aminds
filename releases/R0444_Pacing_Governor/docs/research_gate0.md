# R0444 (pacing / the Real-Time Governor) — Gate 0 research record

**Status:** COMPLETE 2026-09-08. **Protocol:**
`docs/guides/GATE0_RESEARCH_PROTOCOL.md`. Opened on Francesco's mandate
(2026-09-08): the pacing release is the **missing Platform Output component** —
it completes the Custom Chipset milestone's Platform Output track, closes RTF-3
after measurement, and enables the Historical Boot milestone. **Model in
force:** the session on Opus 4.8 (Gates 0/1); Gate 2 blind on Opus (a new
architectural mechanism — the governor — with two ratified deferrals now being
decided; rule-13). The Real-Time Governor ADR stops at Francesco's ratification
(§6.3).

## The corrected criterion (record this first)

Francesco's formal correction (2026-09-08): the operational RTF-3 criterion is
**`busy + output >= 1.15x`** on the busy guest with physical output — his
§4.5.1 decision. The **1.25x** in ADR-0047/0049/0050, the RTF-3 rows and the
Platform Output findings is **stale**; every reading from here is against
**1.15x**. With R0442 shipped, busy + output measured **~1.18x** (Boot 1,
2026-09-08) — already **above** 1.15x. RTF-3 therefore needs only the pacing
release to confirm `busy + output + pacing >= 1.15x` before it formally closes.

## What "pacing" is, and why it is the missing piece

Everything shipped so far is **free-running and ungoverned** (ADR-0044 D3): the
model produces PAL fields as fast as the host allows (~1.18-2.0x real Amiga
time) and the sink draws each into a single framebuffer, tearing on scan-out;
audio is drained to the PWM as produced. A real Amiga runs at **exactly** real
time. The **Real-Time Governor** is what makes the virtual machine present at
real Amiga rate rather than as-fast-as-possible: it paces the model to a
physical clock, and reconciles the model's field/sample production with the
board's actual display refresh and audio consumption. It is the last Platform
Output component; without it the machine does not run at historical speed, and
Historical Boot (running Kickstart 1.3 at real rate) cannot be validated.

## The two deferrals now decidable (ADR-0044 D3; Exec §4.4, ANNEX §A.3)

ADR-0044 D3 deferred the governor and the double-buffering/swap policy to "the
pacing release, with the swap policy its measurement decides." The R0436 (video)
and R0438 (audio) bring-up measurements now exist, so both deferrals are
decidable.

### F-PG1 — Physical clock: own-the-scan-out vs lock-to-display (Exec §4.4)

The pacing clock can be sourced two ways:
- **own-the-scan-out:** the model paces itself to a **physical timebase** and
  lets the HDMI scan-out run asynchronously (tearing tolerated / hidden by
  double buffering). Bring-up datum: R0375 established the AArch64 **generic
  timer at 54,000,000 Hz** on this board ("host wall clock … generic timer at
  54000000 Hz"), a stable monotonic timebase the governor can pace 50 Hz PAL
  fields against precisely.
- **lock-to-display:** the model syncs to the display's own vsync (the HDMI
  refresh, typically 60 Hz), repeating/dropping fields to match. This ties the
  model's rate to whatever mode the firmware granted (R0436: 912x313@… granted
  geometry; the refresh is the firmware's, not necessarily 50 Hz).
The two differ on which clock is authoritative (a §4.4 architectural decision,
Francesco's) and on the buffer policy they imply (own-the-scan-out pairs with
double buffering + a swap; lock-to-display pairs with vsync-timed present). The
ADR decides this on the bring-up evidence.

### F-PG2 — Elastic audio (ANNEX §A.3)

The model produces audio samples at the Amiga's rate; the PWM device consumes
at its own configured rate. R0438 bring-up (Boot 1, 2026-09-08): PWM at
`CM_PWMCTL=0x91` / `CM_PWMDIV=0x2000` / `PWM_CTL=0x2121`, and paced ~3 s gave
`produced=82422 drained=78328 underruns=0 dropped=0` — i.e. the ring already
runs without underrun when the loop is paced to the PWM, but produced != drained
(a ~5% rate mismatch over 3 s). The governor's **elastic** audio path resamples
the model's stream to the device rate with a small tracking adjustment
(ANNEX §A.3), keeping the ring from drifting to underrun/overrun over long runs
without a per-sample fixed-ratio resample cost. The bring-up numbers are the
evidence for the elastic policy and its target rate/latency.

## F-PG3 — The governor's own cost is the risk (the mandate)

A naive governor can be expensive: a full double-buffer present is a whole-frame
copy (912x313x4 = 1.14 MB/field at 50 Hz = ~57 MB/s), and a per-sample
fixed-ratio resample is a multiply per sample. Francesco's **cost mandate:** the
governor must cost **<= 0.03x** of the busy machine — achieved by an *optimized*
governor: double buffering with an efficient (ideally DMA or page-flip) present
rather than a CPU whole-frame copy, efficient line copies, and **low-cost
elastic resampling** (a slow tracking adjustment, not a per-sample fixed-ratio
multiply). R0440 already proved a DRAM-staging DMA copy can be a NET LOSS
(the bytes cross DRAM twice), so the present policy's cost is itself a
measurement, not an assumption.

## F-PG4 — What pacing does NOT change

The model (untouched — pacing lives in the HAL / the bring-up loop and the
governor policy); the Display Representation and the sink boundary; the shipped
draw path (R0442's colour-LUT direct draw); the collision LUT (R0443); the
audio tap/mix (R0438 — pacing consumes its output, does not change it). No new
Amiga hardware behaviour is decided; the governor is a Platform Output
presentation policy (a §21.4 / Platform-Output-convention matter), not a model
change.

## Pre-declared target acceptance (Francesco's, 2026-09-08)

- **Acceptance (the coherent metric — a running paced machine reads ~1.0x by
  design; that is success):** with the governor's full code path active but the
  intentional real-time throttle-wait EXCLUDED from the timing, the residual
  **capacity >= 1.15x** — i.e. after the governor's own overhead the machine
  still runs >= 15% faster than real Amiga time, so it holds real time with
  margin.
- **Cost mandate:** the governor's own overhead **<= 0.03x** of the busy
  machine, = (busy+output) - (capacity with the governor code active,
  throttle-wait excluded), INCLUDING the per-field mailbox flip round-trip and
  the elastic-resampler work (measured, not assumed). Acceptance and cost are
  the same statement (overhead <= 0.03x <=> capacity >= 1.15x). Baseline pinned:
  busy+output = 1.18x (R0442 shipped, target Boot 1); slack is effectively zero.
- **Failure branch:** if `< 1.15x` or the governor costs `> 0.03x` → **not
  shipped**, the precedent recorded/measured, and **governor optimization comes
  before any other lever** (dirty-line skipping, Q-DN-COST — which stay
  reserved).
- **On success:** `busy+output+pacing >= 1.15x` → **RTF-3 CLOSES** and
  **Historical Boot opens** as the next milestone.

## Reserved levers (NOT opened — Francesco's mandate 2026-09-08)

- **Dirty-line skipping — RESERVED.** It **overfits the busy guest** (static
  playfield → apparent gain that will not hold on real software); if ever
  opened, its number against the 1.15x criterion must be read with that caveat.
- **Q-DN-COST (den:window ~31%) — RESERVED.** The largest compute lever but the
  most delicate (the core pixel pipeline).
- **Open trigger for BOTH:** Historical Boot, or real software measured below
  1.15x. Not before.
- **Multicore — HOLD** (Francesco's decision); lockstep and helper-core paths
  remain a registered architectural OPTION with their known triggers.

## What Gate 1 decides (ADR-0052, the Real-Time Governor)

The physical-clock decision (F-PG1: own-the-scan-out vs lock-to-display, on the
bring-up evidence); the elastic-audio policy (F-PG2); the buffer/present policy
the clock decision implies (double buffering + swap, efficient present) under
the cost mandate (F-PG3); the pre-declared acceptance and failure branch above;
and the bounds (HAL / bring-up loop only, model untouched). The ADR stops at
Francesco's ratification (§6.3); blind Gate 2 precedes it.
