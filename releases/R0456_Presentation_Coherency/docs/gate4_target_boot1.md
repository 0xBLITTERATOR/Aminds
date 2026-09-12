# R0456 — Gate 4 target, boot 1: `kernel8-r0456-ks.img` (2026-09-11)

**Performed by Francesco** on the physical Raspberry Pi 4. The session only
reads what he captured.

**The image:** `kernel8-r0456-ks.img`, 785,748 B, sha256 `4f1b77b7…`
(R0449 + R0456, with the Kickstart ROM read in place; never pushed).
**The raw UART capture:** `../tests/target/01-R0456_boot1_ks_target.log`.
**Francesco's verdict:** "ALL OK", with a photograph of the hand screen,
sent in the session ("ecco qui l'immagine ridimensionata, è tutto ok").

## Readings against ADR-0052 A1.3 (pre-declared)

| A1.3 item | reading | verdict |
|---|---|---|
| On screen, the bands stage: eight steady bands until the scale's init | Francesco: all OK | PASS |
| On screen, the scale: **black**, steady (G4T-F2's flashing bands gone) | Francesco: all OK | PASS |
| On screen, Kickstart matches the host frame (photograph) | the photograph shows the host frame's hand, blue disk with grey shutter, "AMIGA Workbench" label upside-down (FAITHFUL, ratified 2026-09-10) and "V1.3" on the light background, with **no stale streaks** (G4T-F1 gone) | PASS |
| Audio, Kickstart stage: `fifo_empty_drains` does not increase from the t=15 s line on | 142 at t=5 s, 214 at t=10 s, then **214 flat** from t=10 s to t=105 s | PASS |
| Audio, the R-PO paced run: `fifo_empty_drains` = 0 and `max_drain_gap_us` < 144 | not in this image; boot 2 | — |
| The binding bar, capacity ≥ 115 | not in this image; boot 2 | — |

## The other figures in the capture

- **The scale** (drawing and flipping every field, with the clean):
  - `fifo_empty_drains=0` and `max_drain_gap_us=39`;
  - `underruns=0`, paced ratio 100, `final_fill=960`;
  - `PWM_STA(after)=0x601`: no GAPO, WERR, RERR or BERR;
  - 31.1 °C, `throttled=0x0`.
- **The diagnostic in R0449's session** (boot 3, which cleaned at the call
  site) read 82 µs on the scale, against 22 µs without the clean. This
  image reads 39 µs, below the 144 µs budget.
- **Kickstart:**
  - ratio 100 in every 5 s window;
  - `max_step_cck` 68,239 in the Copper phase (G3-F1), then 93;
  - `max_drain_gap_us=11,303`, the Copper-held steps the polled path
    cannot drain across. That is R0454's objective, and this image is
    polled by design;
  - 142 → 214 FIFO starvations, all in the first 10 s: the clicks before
    the hand, expected on this image (the run sheet);
  - at most 36.0 °C, `throttled=0x0`.
- **R0375** runs at 3.42× real Amiga speed, every interval within ±8 CCK.

## What this boot discharges

- **G4T-F1** (the stale streaks): the presented half is cleaned before the
  flip (A1.1). Discharged on screen.
- **G4T-F2** (the scale's flashing bands): the framebuffer is cleared at
  the stage start (A1.2). Discharged on screen.

**R0456's Gate 5 still waits on boot 2:** the binding bar (capacity ≥ 115,
under A1.3's validity) and the R-PO paced audio reading.

## Evidence still owed

- **The photograph file.** The photograph was seen in the session; the file
  has not been committed yet. It goes to
  `../tests/target/01-R0456_boot1_hand_photo.jpg`, beside the log, as for
  R0449's boot 3.
