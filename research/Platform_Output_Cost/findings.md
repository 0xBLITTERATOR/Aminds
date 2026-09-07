# Platform Output cost — findings (2026-09-06)

## The measurement, thermally controlled

`none×4` in run order (busy guest, NO sinks, back to back): **123, 49, 49,
49**. Config vs its preceding `none` (thermal-matched): `+hook(no copy)=59`
(warming, between 123 and 49), `+fb=46` (vs none 49), `+fb+audio=46` (vs
none 49). fb base 0x3EADD000 (first GB, cached).

## What it means

1. **Thermal throttling is the dominant effect, by far.** The busy machine
   with no physical output drops from **1.23× (cool, first run) to 0.49×
   (throttled)** after ~40 s of sustained load, and stays there. The Pi 4's
   Cortex-A72 has passive cooling only; sustained 100% load overheats it and
   the firmware throttles the clock (~1.5 GHz → ~1.0 GHz or lower).

2. **The Platform Output CPU cost is SMALL.** Thermally-matched (both runs
   throttled): none 49 → +fb+audio 46, i.e. the framebuffer fill + audio
   tap/drain cost **~6%** of the machine's speed. Earlier boots read
   125→46 and looked like the sink halving the machine; that was ~90%
   thermal throttling in run-order and only ~10% real sink cost. The
   scrutiny (interleaving the control) caught a near-misattribution.

3. **The first-run "cool" figure is itself ~1.23×, below R0435's 1.30×** —
   because the board was already warmed by the prior boot stages
   (R0374/R0375/R0436/R0438) before R-PO ran. A truly cold run needs R-PO
   first (or a cooldown).

## The RTF-3 read

- The earlier "+fb+audio = 0.46× → suspend RTF-3 and open E1" reading was a
  **thermal artifact**, NOT the Platform Output cost. Platform Output does
  not, by itself, erode the machine much (~6%). So the RTF-3 condition's
  trigger (Platform Output erodes below 1.25×) is **not** cleanly met by the
  output cost.
- The **binding constraint on sustained ≥ 1.25× is THERMAL THROTTLING**, a
  cooling/hardware matter (a heatsink or fan on the reference Pi 4), not a
  CPU-efficiency matter. E1 (next-event scheduling) would reduce CPU work and
  thus heat, so it could help indirectly — but opening it now would be
  premature (the E1 rule: no lever quantified/opened without a per-engine PMU
  profile), and it is not the primary lever here; cooling is.
- **RTF-3 cannot be decided from a throttled board.** It needs a
  **thermally-stabilised** busy+output measurement (§ the "recovered"
  definition already says "thermally stabilised"). That requires cooling the
  Pi 4 — Francesco's hardware setup — then re-running R-PO.

## Recommendation

Do NOT suspend RTF-3 / open E1 on the throttled numbers. Record thermal
throttling as the binding constraint. Add adequate cooling to the reference
Pi 4 (heatsink and/or fan) and re-run R-PO thermally-stabilised; the small
(~6%) Platform Output cost then sits on top of a cool baseline, and THAT
number decides RTF-3. Owner: Francesco (the reference platform's thermal
configuration). Trigger: a cooled R-PO run.

## DEFINITIVE measurement (2026-09-06, force_turbo=1, heatsink)

With the ARM locked at 1.5 GHz (force_turbo=1) and cool (33-40 C,
throttled=0x0 throughout), steps/cck identical every run:

| run | ratio | note |
|-----|-------|------|
| none x4 | 125,125,125,125 | busy machine, 1.5 GHz, cool - FLAT (valid control) |
| +hook (no copy) | 125 | the per-line hook+accessor cost ~0 |
| +fb | 118 | framebuffer pixel copy: ~5.6% |
| +fb+audio | 117 | audio tap+drain: +~0.8%; **the RTF-3 figure = 1.17x** |

The frequency (DVFS to 600 MHz) and "thermal" scares were both config
artifacts (unlocked ARM clock); the real Platform Output cost is ~6%,
dominated by the naive per-pixel, free-running framebuffer fill.

## RTF-3 read

- Busy machine (locked, cool) holds **1.25x** with NO physical output.
- Busy + physical output = **1.17x**, which is **below the 1.25x criterion**.
  So the Platform Output cost, as currently implemented, DOES erode the
  busy machine below 1.25x - Francesco's condition (suspend RTF-3, open E1)
  is, strictly, met.
- BUT the ~5.6% shortfall is almost entirely the **naive per-pixel,
  free-running framebuffer fill** (912 individual cached writes per model
  line, every model field at ~62 fps rather than a paced 50 Hz). That is
  the bring-up fill, NOT the shippable one; an efficient fill (DMA / a
  paced 50 Hz blit) - the pacing/display release's job - is expected to
  recover most of it. The hook and audio cost ~nothing.

## Recommendation (Francesco's decision - his RTF-3 condition)

Do NOT open E1 yet. The shortfall is small and sits on the known-naive
framebuffer fill, not on a fundamental CPU-efficiency wall; the
measurement-discipline (fix the known inefficiency before opening a new
lever) and the E1 rule (no E1 without a per-engine PMU profile) both point
the same way. The highest-value next step is the **efficient framebuffer
fill** (the display/pacing release: DMA or a paced blit) and a re-measure;
if busy+output then holds >= 1.25x, RTF-3 closes. Open E1 only if it is
still short after the fill is efficient. RTF-3 stays OPEN meanwhile.
Owner: Francesco.

## Francesco's ruling (2026-09-06) — recorded exception + pre-declared rules

**The literal trigger fired** (busy+output 1.17x < 1.25x). **Not applied
now — recorded, motivated exception:** the dominant erosion (~5.6%) is the
naive per-pixel free-running framebuffer fill, a temporary implementation
already scheduled for replacement by the display/pacing release; the
intrinsic Platform Output cost (hook ~0%, audio ~0.8%) is not a structural
deficit, and the condition was written to detect STRUCTURAL deficits. This
is a one-time exception.

**Pre-declared re-measure decision rule (NO further exceptions after this):**
with the SHIPPABLE (efficient) fill, on the reference config (1.5 GHz
locked via force_turbo=1, cool):
- busy+output **>= 1.25x -> RTF-3 CLOSES**.
- busy+output **< 1.25x -> E1 evaluation OPENS**, its ADR awaiting the
  per-engine PMU profile (the E1 rule) as recorded.

**Standing constraints on the re-measure:**
- The **busy guest is the normative referent** of the criterion; a
  realistic workload is supplementary evidence, not the criterion.
- **No margin revisitation now.** If the re-measure lands at the line
  (1.24-1.25x), the margin is an OPEN, recorded decision then — not an
  automatic outcome.
- **Baseline delta must be explained first:** R0435 busy 1.30x vs this run
  1.25x (the whole headroom) — the cause (clock / thermal / build /
  variance) is identified BEFORE the next number is read.
- **Hedge:** the per-engine PMU profiling session is scheduled in PARALLEL
  with the efficient fill; it does not open E1, it produces the datum E1
  would need if the re-measure fails.

## Baseline delta explained (R0435 1.30x vs R-PO none 1.25x) — required before the re-measure

R0435 busy = 29.126 s (1.30x); R-PO none = 30.225 s (1.25x) — +3.8%. Cause,
ruled in/out:
- **Clock: ruled out.** R0435 had NO force_turbo (config.txt git-log: added
  only 2026-09-06); it caught the boot-turbo 1.5 GHz because R0435's kernel
  had no R0436/0437/0438 stages, so the busy run ran early. R-PO is also
  1.5 GHz (now locked). Same clock.
- **Build flags: ruled out.** Both `-O3 -mcpu=cortex-a72 -flto`.
- **Thermal: ruled out.** R-PO cool (33-40 C, throttled=0x0).
- **Cause = code added since R0435.** `enter_one_cck` gained the R0436
  display-hook and R0438 audio-tap per-CCK checks (a NULL-check each even
  when detached), and R0436/0437/0438 grew `am_chipset_t` (aud_outsample)
  and `am_bus_t` (two sink pointers) -> a slightly larger hot-path working
  set. Estimated split of the ~3.8%: ~0.6% the two per-CCK NULL checks
  (134.78M CCK x 2 branches), ~1-2% struct/cache footprint, ~1-2%
  run-to-run/thermal variance. All benign and incremental — the cumulative
  cost of adding the display+audio sink plumbing, not a regression.

**Consequence for the re-measure:** the honest current baseline is ~1.25x
(the busy machine WITH the Platform Output plumbing present, sinks
detached); R0435's 1.30x predates that plumbing. The pre-declared rule
reads busy+output against THIS baseline, on the reference config.

## Re-measure result (2026-09-06) — the pre-declared rule FIRES: E1 opens

The efficient-fill re-measure ran on the reference config (force_turbo=1,
heatsink, cool 43-45 C, `throttled=0x0` throughout), busy guest, frozen
R0375 method. The four `none` controls were **flat at 125** (1.25x), so
the numbers below are the real sink cost, not thermal decay:

- **none (baseline busy, no output) = 125** -> 1.25x
- **+fbeff (efficient shippable fill, display only) = 117** -> 1.17x
- **+fbeff+audio = 116** -> 1.16x

**Applying the pre-declared rule (NO further exceptions):**
busy+output = 116 (1.16x) **< 125 (1.25x)** -> **RTF-3 does NOT close; E1
evaluation OPENS.** 116 is not at the line (1.24-1.25x), so the margin is
not an open decision — the rule fires cleanly.

### The exception's premise is REFUTED (the decisive finding)

The one-time exception was granted on the premise that the dominant ~5.6%
erosion was the *naive per-pixel VOLATILE fill* — a temporary
implementation artifact that a shippable (batchable) fill would remove.
The efficient fill tests exactly that: `efficient_on_line` drops the
`volatile`, letting the compiler emit wide/vectorised stores instead of
one forced store per pixel. The result:

- naive volatile fill: **+fb = 118** (1.18x)
- efficient batchable fill: **+fbeff = 117** (1.17x)

**One point.** Removing the per-pixel-volatile constraint recovered
essentially nothing. The erosion is therefore **not instruction-bound
(compiler batching) but memory-bandwidth-bound**: writing every pixel of
every displayed line into the single framebuffer each frame costs the CPU
core the same whether the stores are wide or narrow, because the bottleneck
is the store bandwidth to the framebuffer, not the store count. This is a
STRUCTURAL cost of a CPU-driven full-frame fill, not the temporary artifact
the exception assumed. The premise that motivated the one-time exception is
falsified by measurement; the pre-declared rule (which anticipated exactly
this "if it is still short after the fill is efficient") governs, and E1
evaluation opens.

> **SUPERSEDED (2026-09-08, by the R0441 target result below).** The
> "memory-bandwidth-bound / store bandwidth to the framebuffer" reading in
> this sub-section was *provisional*: it was the best inference available
> when only store-*coalescing* had been tested. R0441 then halved the store
> BYTES (and the flush cache-lines) with no benefit, and R0440 moved the
> store off Core 0 with a regression — together refuting the bandwidth
> reading. The corrected conclusion (see "R0441 target result" below) is
> that the cost is **per-pixel WORK on Core 0**, not store bandwidth. R0442
> (the colour LUT) tests whether the conversion arithmetic is that work.

### Two candidate remedies (E1's evaluation to weigh, not decided here)

1. **E1 (next-event scheduling of the model engines)** — make the *model*
   faster so the busy machine sits well above 1.25x and can absorb the ~6%
   output cost. E1's ADR is what opens now, and it AWAITS the per-engine
   PMU profile (the E1 rule) before it can be quantified from data. Building
   that profile is the immediate next step.
2. **DMA-offload the framebuffer blit** (display/pacing release's design
   space) — take the pixel copy off the CPU core entirely (VideoCore/DMA
   engine does the transfer), so the ~6% never lands on Core 0. This could
   recover the headroom WITHOUT E1. It is not E1's lever and is recorded
   here so E1's evaluation weighs it against the scheduling change rather
   than assuming E1 is the only path.

Both are surfaced; neither is chosen here. The rule opened E1 evaluation,
and E1 evaluation needs the PMU profile — so the per-engine PMU profiling
instrument (previously the parallel hedge) is now on the critical path and
is built next.

### Reproduction (2026-09-06, second boot)

An independent second boot on the same config reproduced the re-measure
exactly: cold start 35.5 C (vs 43.8 C the first time), `throttled=0x0`
throughout, `none` x4 = 125 125 125 125, `+hook=125`, `+fb=118`,
`+fb+audio=117`, **`+fbeff=117`, `+fbeff+audio=116`** — the same steps
(26,885,971) and CCK (134,784,170), wall times within 0.1%. The rule's
outcome (E1 evaluation open) rests on two boots, not one, and the 8 C
difference in starting temperature moved nothing — the sink cost is not
thermal.

## R0441 target result (2026-09-08) — 16-bpp measured; byte-proportionality REFUTED

Lever A shipped to the board (release/r0441-display-16bpp). The firmware
GRANTED depth 16 (`granted depth=16 pitch=1824 order=RGB path=rgb565`, no
fallback); the eight bands appeared in the expected colours, no R/B swap.
Capture log: `releases/R0441_Display_16bpp/tests/target/01-R0441_target.log`.
Cool session: temp 34.5→41 C, `throttled=0x0` throughout, `none` FLAT.

| run | ratio | note |
|-----|-------|------|
| none x4 | 123,123,123,123 | busy, 1.5 GHz, cool — FLAT (control valid within ±1) |
| +hook | 123 | per-line hook ~0, as before |
| +fbeff (16bpp display) | 114 | display erosion 123→114 |
| +fbeff+audio | 113 | audio tap ~1 pt; **the R0441 figure = 1.13x** |

**The D4 validity floor is technically VOID, and I own the error.** The
pre-declared floor was "`none` flat within ±1 AND `none` ≥ 124". `none` came
in at 123, so the block is strictly void. But 123 is NOT thermal decay
(cool, flat, throttled=0) — it is R0441's own code image shifting the busy
hot path ~1.2% under -O3 -flto (the same layout sensitivity R0439 showed);
a re-run yields the same 123. The floor was **mis-anchored** to the 32-bpp
image's 125; it should have been a relative floor (no decay across the
session) or a per-image cold-`none` anchor. Author's error, surfaced, not
worked around — the criterion is not reinterpreted after the fact to escape
the void; the formal Gate 5 close and the floor-definition fix are
Francesco's.

**The finding is robust regardless of the void absolute**, because it rests
on the RELATIVE erosion within one flat-control session:

- 16-bpp display erosion = 123 → 114 = **+7.7%** of the run
- 32-bpp display erosion = 125 → 117 = **+6.8%** of the run (above)

**Halving the framebuffer bytes did NOT reduce the display cost** — it is
marginally worse. **The byte-proportionality hypothesis (F-16-1, D4's
premise) is REFUTED** — D4's failure branch fires exactly as pre-declared,
and ADR-0049's "Future implications" anticipated this precise outcome. The
display cost is **per-pixel WORK on Core 0** (~285K colour conversions +
stores/frame: 912×313), NOT framebuffer byte bandwidth and NOT the store
target — the store *width* (str vs strh) and the byte count are both
irrelevant; the ~10-op conversion executed per pixel is the cost.

### The triangulation across three attempts (the decisive synthesis)

| lever | mechanism | result |
|-------|-----------|--------|
| R0439 | Denise fast path (model) | regression (+24 cyc/CCK in window) |
| R0440 | DMA line copy off Core 0 | regression (DRAM crossed twice) |
| R0441 | 16-bpp (half the bytes) | no help (byte width is not the cost) |

Three non-recoveries locate the cost precisely: it is neither the model
engine's speed, nor the store bandwidth, nor the byte count. It is the
**per-pixel conversion work on Core 0**. The lever that follows is reducing
that work directly:

1. **A 4096-entry colour LUT** — precompute every 12-bit→pixel value once;
   the per-pixel path becomes ONE indexed load replacing the ~10-op
   conversion. Fidelity-neutral (same output), and it attacks the term the
   three failed levers proved is dominant.
2. **Dirty-line skipping** — redraw only lines whose Display Representation
   changed since the last frame. Orthogonal to the LUT; compounds with it.

R0441 SHIP GATE: `+fb16+audio ≥ 120` required; measured 113 — a 7-point
miss, larger than the 2-point baseline shift, so it fails at ANY honest
baseline. **R0441 does not ship**; the shipped sink stays 32-bpp XRGB8888.
