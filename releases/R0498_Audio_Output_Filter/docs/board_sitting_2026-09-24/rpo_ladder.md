# `r0498-stage`, 2026-09-24 — ADR-0045 A1.5's owed ladder: RTF-3 CLOSES, and the cost is located

## 1. The verdict A1.5 was owed

```
[R-PO+pacing] busy+output=133  +pacing(capacity)=131  paced(throttle ON)=100
```

**Pre-declared and binding (A1.3, Francesco, 2026-09-11): capacity ≥ 115.**

| quantity | read | bar | margin |
|---|---|---|---|
| **+pacing (capacity)** | **131** | ≥ 115 | **+16** |
| busy+output | 133 | ≥ 115 | +18 |
| paced (throttle ON) | 100 | ≈ 100 | holds real time |

**RTF-3 CLOSES. ADR-0045 A1.5 is discharged and R0498 is free to
freeze.** Validity holds as D4 requires: the `none` control is **flat
×4 — 143 143 143 143** — and `throttled=0x00000000` throughout, at
40.4 → 55.5 °C.

## 2. The ladder moved, and the comparison is legitimate to the unit

| | 2026-09-23 `r0490-stage` | 2026-09-24 `r0498-stage` | Δ |
|---|---|---|---|
| none (flat ×4) | 146 | **143** | −3 |
| +hook | 146 | 143 | −3 |
| +fb | 139 | 136 | −3 |
| +fb+audio | 135 | 133 | −2 |
| capacity | 132 | **131** | −1 |
| paced | 100 | 100 | 0 |

**The guest workload is IDENTICAL to the unit on both dates —
`steps=26885971 cck=134784170`, on every single run of both captures.**
That is the standing measurement rule's strongest basis, satisfied
exactly rather than approximately: any difference in wall time is the
host cost of modelling *the same work*.

Mean `none` wall time: **25,934.5 ms → 26,499.4 ms, +564.9 ms, +2.18 %**
— which agrees with the ratio's 146 → 143 (−2.05 %).

## 3. What moved it — and what is excluded by the measurement itself

`src/machine/` changed in exactly two releases between the two images.

**R0496 is EXCLUDED, and not by argument — by the step count.** The stage
guest executed **26,885,971 steps in both images, identical to the
instruction**. R0496 changes the blitter's nasty-off grant cadence; where
that bites, the step count moves — on the demo it moved **+15.1 %**
(R0499-OQ1's discharge). Here it did not move by one instruction, so this
guest never contends with a nasty-off blit.

**R0497 touched only `src/hal/rpi4/main.c` and its CMakeLists** — the
boot path, not the stage run. It cannot execute during the ladder.
*Named as a residual confounder and not dismissed:* building five stages
out changes the image's code layout, and layout can move instruction-cache
behaviour in code that is not itself changed. Unquantified.

**That leaves R0498, and its mechanism fits exactly.** The audio output
stage — the four-channel mix **and** the five-pole filter — runs on the
machine path at **every 64th colour clock, whether or not a sink is
attached**. This run: **134,784,170 CCK ÷ 64 = 2,106,002 invocations**,
all of them in the `none` configuration where nothing is listening.

## 4. Two disclosures, and the second is a lead

**(a) The unconditional run is REQUIRED, not an oversight.** The filter
carries state. Skipping it when no sink is attached would make the
machine's audio output depend on whether someone is listening — the
observable state would differ between an attached and a detached run,
which is precisely the hidden coupling the architecture forbids. **The
cost is the price of determinism, in the same shape as R0496's three
points being the price of node012B's correctness.**

**(b) 268 ns per invocation is higher than the arithmetic explains, and
this is a concrete optimisation lead.** 564.9 ms over 2,106,002
invocations is ≈ 268 ns each — on a 1.5 GHz A72, ≈ 400 cycles for two
biquads, one real pole and a four-channel mix, i.e. on the order of
fifteen multiply-accumulates in Q30/int64. **Four hundred cycles for
fifteen MACs is not what that arithmetic costs.** Either more work sits
in this path than the filter's own, or the implementation is inefficient
on this core. **Not attributed here, and not fixed here** — recorded as a
lead for the optimisation programme, whose §2b table already carries the
filter at 0.23 % of the demo's host time.

## 5. Consequence for `r0498-bench`'s one lost point

The bench capture read `ratio` 94 where `r0496-bench` read 95, and that
point was recorded **unattributed** pending this ladder. **It now has
support:** the same unconditional audio-output path costs ≈ 2 % of the
stage's baseline at identical guest workload. It is not proof — the two
are different workloads and no conversion is made between them (brief
§19) — but the mechanism is identified, measured on the board, and
R0496 is excluded by a step count rather than by reasoning.
