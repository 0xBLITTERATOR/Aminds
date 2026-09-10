# Next target session — one scaletta for the pending readings (2026-09-09)

All images are in `~/aminds-target-images/`. Capture the **raw UART** of
every boot to a file (the whole log, not a summary) and commit each under
its release's `tests/target/`. `throttled` must read `0x0` throughout every
boot; a boot with any other value is void for its arm.

## 1. R0444 — pacing governor — DONE 2026-09-09 (SHIPPED, RTF-3 CLOSED; `releases/R0444_Pacing_Governor/docs/gate5_reading.md`)

`kernel8-pacing.img` (521,320 B, sha `8a8b4c2c`). Read per
`releases/R0444_Pacing_Governor/docs/gate4_handoff.md`: the bands (double-
buffered, tear-free) and the `[R-PO] +pacing` block — capacity ≥ 1.15×
(⇔ overhead ≤ 0.03×), paced ≈ 1.0×. Closes RTF-3 or not.

## 2. R0445 — Denise pipeline hoists (ADR-0053 D4, two profile boots)

`kernel8-E-base-arm.img` (main before R0445, 526,444 B, `c0f6d987`) then
`kernel8-E-r0445-arm.img` (527,340 B, `26f6f75d`). Both: engine-profile
image, busy_real. Read `den:window` **net cyc/CCK** in each capture.
**R0445 is KEPT iff the R0445 arm's `den:window` is ≥ 7 % below the base
arm's; otherwise (null or worse) it is reverted** (one revert of
`eb883876`, pre-declared). Record `den:border` and `den:vclosed` too.

## 3. R0446 — Denise deferred + quiet run (ADR-0054 D5, first reading, two ordinary boots)

`kernel8-S2-base.img` (518,472 B, `3c6d3c5b`) **first**, then
`kernel8-S2-spike.img` (522,600 B, `5eff1e00`), each from a cold power-on.
Ordinary (non-profile) boots: the R-PO stage prints thirteen `[run]
steps=… cck=… wall_ms=…` lines; the six `none` runs are the **1st, 3rd,
5th, 7th, 10th and 13th** (n0 sits between `[health before n0 (cold)]` and
`[health after n0]`; each `none`'s integer ratio also appears in the
thermal-control / EFFICIENT / LUT summary lines).

Reading (pre-declared, unmovable): per boot, the **median of the six `none`
`wall_ms`** (mean of the 3rd and 4th sorted). **Gate 3 of R0446 opens iff
spike ≤ 96.5 % of base** (≥ 3.5 % faster; the integer ratio should show
≥ 5 units, corroboration only). Validity: the six `none` ratios flat within
±1 and `throttled = 0x0`; `steps`/`cck` identical between the two arms. A
void boot is re-booted once if time allows; otherwise nothing is decided.
Below the threshold the ADR is withdrawn (no code), as R0439 was.

Optional, if time allows: `kernel8-S2-spike-arm.img` (profile, 530,076 B,
`e2511f32`) against `kernel8-E-r0445-arm.img` — the class picture only
(`den:quiet/RUN` + its clock-coverage line); it decides nothing.

## 4. R0447 — audio rate match (one ordinary boot, after the others)

`kernel8-r0447-audio.img` (523,008 B, `0a65dc1e`) — main + the PWM clock
matched to the tap (54 MHz / 1, range 974). Read: `[R0447] drain rate over
the ~3 s = …` should be **≈ 55,441 pairs/s** (was 26,367); in the pacing
stage the line `elastic (PACED run only, R0447): … ring_dropped=0 …
final_fill≈2048 … underruns=0`, `dups` a few hundred over the run. And
**listen**: the 3 s tone at the start and the paced run should be free of
the periodic artefacts the saturated ring produced. If the drain rate reads
~27,700 the board refused DIVI 1 — tell me, the fallback (range 487) is
built next.

## What each outcome triggers (all mine, after your captures)

- R0444: Gate 5 reading → RTF-3 closes and Historical Boot opens, or the
  governor is optimised first.
- R0445: kept, or reverted by one commit with the pre-declared record.
- R0446: Gate 3 on Opus with `docs/gate3_brief.md`, or withdrawal.
- R0447: merge + the C-AO-R1 convention recorded, or the fallback image.

## 4. R0446 — SECOND A72 reading (ADR-0054 D5, the ship gate; added 2026-09-10)

Sections 1–3 are DONE (R0444 shipped; R0445 kept; R0446's first reading
passed at 6.81 %). What remains is the reading that decides whether R0446
stays on main: **`kernel8-R0446-base.img`** (main before the merge,
`d5e28095`, 526,296 B, `0a7d9186`) **first**, then
**`kernel8-R0446-spike.img`** (the merge commit `5f059e84`, 528,152 B,
`10cd40d6`), each from a cold power-on. Same instrument as section 3, same
positions of the six `none` runs, same statistic (median `wall_ms`, mean of
the 3rd and 4th sorted), same threshold: **KEPT iff spike ≤ 96.5 % of
base**; same validity gates (`none` flat ±1, `throttled = 0x0`, identical
`steps`/`cck`). Paste the whole UART of each boot. Both images play the
C-major scale first (R0447's standing audio VERIFY, ~10 s) — nothing to
decide there, but if you hear a crackle, say so. Below the threshold the
merge is reverted (one commit), pre-declared; at or above it R0446 is
SHIPPED and ADR-0054's status closes.
