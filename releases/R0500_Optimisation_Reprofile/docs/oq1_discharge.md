# R0499-OQ1 — DISCHARGED 2026-09-24: the hypothesis is confirmed, and the three points are the price of being right

**MEASURED, HOST, five passes per build**, phase-anchored on
`bplcon0=$2000`, `tools/research/oq1_grant_cadence.sh` with
`OQ1_PASSES=5`, Kickstart 1.3 + `Capricorn One (Cydonia).adf` read in
place. `b4145f57` (R0496 Gate 3) against `b4145f57^` = `4b296ab5`, which
isolates R0496 from R0497 and R0498. Raw output beside this file.

## The result

Interior windows only — the first and last straddle the phase boundary
and the instrument marks them not comparable:

| window | `steps` before | `steps` after | Δ | `host_ms` before | `host_ms` after | Δ |
|---|---|---|---|---|---|---|
| 9250–9500 | 1,331,404 | 1,532,884 | **+15.13 %** | 841.9 | 880.2 | +4.55 % |
| 9500–9750 | 1,330,006 | 1,530,361 | **+15.06 %** | 847.0 | 886.1 | +4.62 % |

## Why this is a result and not a noisy reading

**Two independent reasons, and the first is the decisive one.**

**1. `steps` is a GUEST-side count, and brief §19 does not apply to it.**
It is the number of instructions the modelled 68000 executes in 250
frames of Amiga time — a property of the machine model, **identical on
the host and on the board**. Unlike `host_ms` it is not a host
measurement being carried to the target; it is the same number in both
places. It is also **deterministic**: the same build, ROM and ADF give it
exactly, with no spread at all. **+15.1 %, reproduced on two independent
windows to within 0.07 points, is not a statistical claim.**

**2. The `host_ms` rise clears the spread on the cleaner window.** On
9500–9750 the two builds' observed ranges are **disjoint** — before
834.6–861.1, after 871.8–911.3 — so the difference is larger than the
run-to-run variation that the 2026-09-24 control warned about. On
9250–9500 they overlap by 1.4 ms out of ~50 and the reading there is
suggestive rather than conclusive. **One window carries this, not two.**

## The attribution

**R0496's changed nasty-off grant cadence makes the guest execute ≈ 15 %
more instructions in the same Amiga time in the demo's heavy phase.** The
board must execute them too. That is the mechanism behind the heavy
phase reading `ratio` 95 on `r0496-bench` where it read 98 on
`r0484-bench`, and **R0499-OQ1's hypothesis, recorded on 2026-09-24 as a
hypothesis, is confirmed.**

**Stated without the conversion brief §19 forbids:** the host cost rose
**+4.6 %** and the board reading fell **3 points**. These are two
different measurements in two environments and **neither is derived from
the other**; what they share is direction and order of magnitude, and
what actually links them is the guest-side `+15.1 %`, which is the same
number in both places.

## What this means, and it is not what it looks like

**The machine did not get slower by becoming wrong. It got slower by
becoming right.** ADR-0036 A2 is the historically correct rendering of
node012B: against a nasty-off blit the 68000 obtains a slot every ≈ 5
colour clocks, not every 8. The guest legitimately executes more
instructions because a real Amiga would have executed them. The previous
reading was cheaper because the model was under-serving the CPU.

Under Manifest §7.3 — Historical Fidelity above Performance — **the three
points are an accepted cost, not a regression to be reverted.** No
rollback of R0496 is proposed or warranted.

**The consequence for the optimisation programme is that its bar moved.**
Benchmark 1's gap was quoted as ≈ 5 board points from the `r0496-bench`
reading; that reading already contains this cost, so the figure stands —
but the programme now knows that ≈ 3 of those points were bought
deliberately, in exchange for correctness, and may not be recovered by
undoing the thing that bought them.

## Register consequence

- **R0499-OQ1: DISCHARGED**, attributed, owner Custom Chipset released.
- **R0487 §6's "2 % remaining margin" stays superseded** — it rests on
  the `r0484-bench` reading, taken before this cost existed.
- The `cck/step` shift is corroborating and was noticed first: R0487
  measured **13.32** on this phase pre-R0496; the locator pass of this
  release reads **11.6** on the shipped build. A shorter mean step in
  colour clocks is the same fact seen from the other side.
