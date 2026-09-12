# Target speed variance — the sitting's reading (2026-09-12)

**Performed by Francesco** on the physical Raspberry Pi 4, seven boots in
the pre-declared order, each read to the `*** R0375 PASS ***` line. The raw
captures are in `data/`. Research (Roadmap §6): no Gates, and the
conclusion may be discarded.

## What was read

Every boot ran the same frozen R0375 guest: 26,916,013 steps,
134,782,603 CCK = 38.000 s of Amiga time, and every one of the twenty
interval lines is identical across all seven boots. **The workload is
identical, so the wall clock is the whole measurement.**

| # | image | wall clock | R0375 | against v0 |
|---|---|---|---|---|
| 1 | `kernel8-r0456-rpo.img` (control) | 11.058 s | **3.436×** | −0.77 % |
| 2 | `kernel8-lay-v0.img` (today's `main`) | 11.144 s | 3.410× | — |
| 3 | `kernel8-lay-v1-shift1k.img` | 11.157 s | 3.406× | +0.12 % |
| 4 | `kernel8-lay-v2-shift2k.img` | 11.153 s | 3.407× | +0.08 % |
| 5 | `kernel8-lay-v3-align64.img` | 11.913 s | **3.190×** | **+6.90 %** |
| 6 | `kernel8-r0459-ks.img` (control) | 11.830 s | **3.212×** | +6.16 % |
| 7 | `kernel8-r0456-rpo.img` (control) | 11.058 s | **3.436×** | −0.77 % |

## The pre-declared rule, applied

**"Controls 1 and 7 within ±0.02× of 3.43×, and 6 within ±0.02× of 3.21×:
the images differ, and the board does not."** That is the branch taken.
- Boots 1 and 7 read **3.436×** — and not merely within tolerance:
  **11.058 s twice, to the millisecond**, an hour and six boots apart.
- Boot 6 read **3.212×**, its morning value.
- **The board's contribution is below 0.01 %.** Every cross-session
  comparison of R0375 made on this board is therefore sound as it stands;
  the thermal caveat the register row carried is discharged for these
  readings.

**"If V0–V2 also spread by more than 0.05× on identical source, layout is
the cause."** They did **not** spread: 3.410×, 3.406×, 3.407×, a range of
0.004× (13 ms). Moving every byte of code by 1 KiB or 2 KiB is neutral.

By the letter of the rule that sends the next step to PMU attribution. But
the sitting also produced a pattern the rule anticipates only as "any other
pattern is reported as it is", and it is decisive:

**V3 is the same source as V0, with one build flag added
(`-falign-functions=64`), and it is 6.90 % slower.** Nothing else differs:
same tree, same guest, same board, same session.

## What this establishes

1. **The board is not the cause,** and neither is its temperature.
2. **The model is not the cause.** The step and CCK counts are identical to
   the unit, in every boot, as they were on 2026-09-11.
3. **The cause is the image, and a layout property of it can cost about
   7 %** — measured, not inferred, by V3 against V0.
4. **It is not a uniform-address effect.** Displacing all code by 1–2 KiB
   changes nothing, so the mechanism is not where the code sits, but how
   the hot functions sit **relative to each other** — the aliasing
   candidates the plan named (the A72's I-cache and branch predictor).
5. **The day's unattributed slowdown is the same phenomenon.**
   `kernel8-r0459-ks.img` is the same source as V0 in a different build
   configuration, and it is 6.16 % slower — the size of the effect V3
   demonstrates. That is now a supported hypothesis, not an unexplained
   observation. **Confirming the mechanism needs the PMU** (I-cache misses,
   branch mispredictions), which is the next measurement.
6. **`-falign-functions=64` is not the remedy.** It is the worst reading of
   the sitting.

## What follows

- **The register row "An unattributed ~3 % slowdown of the final image" is
  answered** in its own terms: not the board, not the model, the image's
  layout. It is replaced by a row that carries the measured magnitude.
- **A layout policy has to be a decision, chosen by measurement** — the
  step the plan named. It is a Platform Output release of its own
  (Manifest §28.3), and ADR-0056 A3.5 already requires it **before** the A3
  images are built, because D8.6 binds at capacity ≥ 115 and boot B read
  122: a 6 % image-level loss can fail a binding item for a reason that has
  nothing to do with delivery.
- **Every performance figure in the project carries an image-level
  uncertainty of about 7 %** until that policy exists. Comparisons between
  images are only sound when the images are built from the same tree with
  the same flags — which is what the frozen R0375 method already requires,
  and what this sitting confirms is necessary.
