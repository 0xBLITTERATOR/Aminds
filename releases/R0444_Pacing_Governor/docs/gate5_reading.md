# R0444 — Gate 5 reading of the target boot (2026-09-09)

**Capture:** `tests/target/01-R0444_target.log` (raw UART as pasted by
Francesco; the bands photo inspected: eight clean stripes, orange only at the
bottom, no seam — the double-buffered path presents coherently).
**Image:** `kernel8-pacing.img`, 521,320 b, sha256 `8a8b4c2c…`, branch
`release/r0444-pacing-governor` (main at R0443 + R0444; R0445 not in it).

## Validity (ADR-0050 D4's floor, carried)

`none` ×4 = 123 123 123 123 (flat); `throttled = 0x0` at every `[health]`
line; temperature 34.0 → 40.9 °C across the boot. **Valid.**

## The pre-declared D5 reading

| quantity | printed | rule | result |
|---|---:|---|---|
| busy+output (shipped LUT sink + audio) | **118** (wall 31,964 ms) | baseline pinned 1.18× (R0442 Boot 1) | re-measured in-session, identical |
| +pacing **capacity** (governor path active, every sync-wait excluded) | **117** (32,427 ms) | **≥ 115** | **PASS** |
| governor **overhead** = busy+output − capacity | **0.01×** | **≤ 0.03×** | **PASS** |
| **paced** (throttle ON) | **100** (37,996 ms for 38,000 ms of Amiga time) | ~1.00× (D4c) | **PASS — real time held to 4 ms in 38 s** |
| flip readback | `resp=0x80000000 yoff=0` | D4a/b: 2× virtual height granted (`virt_h=626 double_buffered=1`), flip accepted | **PASS** |
| elastic underruns | **0** | D4d: underruns = 0 | **PASS** |

**D5's pre-declared consequence applies: R0444 SHIPS and RTF-3 CLOSES.**
Historical Boot opens (the milestone step Francesco's 2026-09-08 directive
tied to this reading).

## D4(d), the part that is NOT discharged — recorded with owner and trigger

`elastic: drops=3806 dups=0 final_fill=4095`. Two facts and one reading:

1. The counters are reset only at init, so `drops` accumulates over the
   busy+output run, the capacity run (throttle OFF, ring in
   drop-on-overrun — it MUST drop) and the paced run; the figure cannot be
   attributed to the paced run alone from this capture.
2. `final_fill = 4095` = the ring FULL at the end of the paced run. ADR-0052
   D3's controller corrects **one sample per field**; the R0438 stage in the
   same boot measures the rate mismatch at 82,397 produced vs 78,303 drained
   in ~3 s ≈ **5.2 % ≈ 27 samples per field**. One per field cannot hold the
   fill; the ring saturates and the excess is discarded by the ring's own
   drop-on-overrun — continuous sample loss in paced mode (audible as
   periodic artefacts; no listening report yet).

ADR-0052 D3 pre-declared exactly this: *"the actual target fill level and
controller gain are tuned as the D4(d) VERIFY"*. The reading of D4(d) is
therefore: **underruns = 0 discharged; the gain is undersized for the
measured mismatch by ~27×; tuning owed.** It does not touch the D5 rule
(capacity/overhead/paced), and pacing itself is proven (1.00×). Owner and
trigger in the state file's register: **R0447** — the elastic gain sized to
the measured mismatch (a proportional per-field correction, or the PWM clock
matched to Paula's rate — decided at its Gate 0), counters reset per run and
printed per run, verified by the paced run's own `drops/dups/final_fill`
and Francesco's listening.

## Other readings in the same capture

R-PO: `+fbeff` 115 / `+fbeff+audio` 114, `+lut` 119 / `+lut+audio` 118 vs
`none` 123 — identical to R0442 Boot 1 (the collision LUT is neutral on the
uniform busy guest on the A72, as Boot 2/3 showed). R0375: 2.01× on the
timed guest. All bring-up stages PASS.
