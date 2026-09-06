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
