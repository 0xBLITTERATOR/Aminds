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
