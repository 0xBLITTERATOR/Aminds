# R0446 — Gate 5 reading: the SECOND A72 reading (ADR-0054 D5, the ship gate), 2026-09-10

**Verdict: KEPT — spike median `wall_ms` 28,141.0 vs base 29,681.5 =
94.81 % of base, i.e. 5.19 % faster, against the pre-declared, unmovable
bar of ≤ 96.5 % (≥ 3.5 %).** R0446 is SHIPPED on main (`5f059e84`).

## The two boots

| arm | image | commit | the six `none` `wall_ms` (positions 1, 3, 5, 7, 10, 13) | sorted | median (mean of 3rd and 4th) |
|---|---|---|---|---|---|
| base | `kernel8-R0446-base.img` 526,296 B `0a7d9186` | `d5e28095` (first parent) | 29,691 29,684 29,679 29,681 29,682 29,676 | 29,676 29,679 **29,681 29,682** 29,684 29,691 | **29,681.5** |
| spike | `kernel8-R0446-spike.img` 528,152 B `10cd40d6` | `5f059e84` (the merge) | 28,133 28,141 28,142 28,142 28,141 28,139 | 28,133 28,139 **28,141 28,141** 28,142 28,142 | **28,141.0** |

Raw captures: `tests/target/03-R0446_second-base.log`,
`04-R0446_second-spike.log` (the whole UART of each boot, as pasted).

## Validity gates (all met)

- `none` flat within ±1 on both arms: base 127 128 128 128; spike 135 135
  135 135.
- `throttled = 0x0` at every health line of both boots (base 37.9 → 41.8 °C,
  spike 32.1 → 38.9 °C).
- Identical workload across arms: every `[run]` line `steps=26885971
  cck=134784170`; the timed guest 26,916,013 steps / 134,782,603 CCK on both.
- The spread of the six `none` values is 15 ms on the base arm and 9 ms on
  the spike arm; the difference of the medians is 1,540.5 ms — two orders of
  magnitude above the spread.

## Side readings (corroboration, decide nothing)

| figure | base | spike |
|---|---|---|
| integer `none` ratio | 128 | 135 (+7 units; ≥ 5 expected) |
| busy+output (`+lut+audio`) | 119 | 125 |
| R-PO +pacing: busy+output / capacity / overhead | 120 / 117 / 0.03× | 127 / 125 / 0.02× |
| paced (throttle ON) | 1.00× | 1.00× |
| R0375 timed guest (display-less) | 2.05× | 3.39× |
| R0447 scale: `fifo_empty_drains` / worst gap | 0 / 29 µs | 0 / 20 µs |

Francesco's ear on both arms: no crackles on the scale ("NO scoppiettii").

## What this closes

ADR-0054's two pre-declared A72 readings are both taken and both passed
(first: 6.81 % on the prototype form; second: 5.19 % on the shipped,
amended form built from the merge commit against its first parent). The
Amendment A1 argument that the shipped code is back in the population the
first reading measured is borne out: 6.81 % (prototype, against a base
without R0445/R0447) and 5.19 % (amended, against a base with them) are the
same order of gain on a smaller residual. The whole machine on the
representative guest with every Platform Output sink attached reads 1.25×
real Amiga speed (busy+output 125 on the busy_real guest), against RTF-3's
1.15× criterion (closed at R0444 at 1.18×).
