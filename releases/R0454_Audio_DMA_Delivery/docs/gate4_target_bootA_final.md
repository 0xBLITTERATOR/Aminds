# Final session, boot A: `kernel8-r0454a2-ks.img` (2026-09-11)

**Performed by Francesco** on the physical Raspberry Pi 4.
- **The image:** 799,032 B, sha256 `23b4a301…`. It carries `main`, R0449,
  R0458 and R0454 (A1 + A2).
- **The raw capture:** `../tests/target/05-R0454a2_bootA_ks_target.log`,
  through t = 145 s.
- **The photograph:** `../tests/target/05-R0454a2_bootA_hand_photo.jpg`.
- **Francesco's words:** "Tutto come previsto, test con esito positivo"
  (everything as expected, the test passed), against the run sheet's
  expectations:
  - the tone and the scale on the LEFT;
  - no clicks;
  - the sequence black → dark grey → lighter grey → white → the hand at
    about 4 s, with no green and no bands.

## R0458 (ADR-0027 A1): PASS on both target items

| acceptance | reading | verdict |
|---|---|---|
| 5: the pre-hand screens and the hand | as expected, with no green and no bands (Francesco), and the hand clean (photograph). `max_step_cck` = **248** in the first window, the host figure exactly, then 93 | **PASS** |
| 4: R0375 within 3.40–3.46× | **3.40×** (11.172 s), at the band's lower edge. The Copper is not exercised there: `cop_tick` returns at the DMA gate before the new HALTED test | **PASS** (edge, stated) |

## R0449: PASS

| acceptance | reading | verdict |
|---|---|---|
| 5: the banner, the LED, ≥ 60 s at 1.00×, `throttled` 0x0, no failing step | the banner and LED lines as before; `ratio=100` on every line to t = 145 s; `throttled=0x0` | **PASS** |
| 6: the hand screen | clean (photograph) | **PASS** |
| 7: `fifo_empty_drains` does not increase from the t = 15 s line on | **0 on every line from t = 5 s** | **PASS** |
| 4: the scale plays clean | by ear (Francesco), and the counters below | **PASS** |

## R0454 (ADR-0056 D8 as amended by A2)

| D8 item | scale | Kickstart, window [prime, 60 s] |
|---|---|---|
| D8.1, by ear | no clicks (Francesco) | no clicks (Francesco) |
| D8.2: holds, late links, `fifo_empty_seen`, errors, stalls, `STA(end)` | 0, 0, 0, 0, 0, `0x600`: **PASS** | 0, 0, 0, 0, 0, `0x600`; `path=dma`, `fallback=none`: **PASS** |
| D8.3: `max_producer_gap_us` < 27,700 | 40: **PASS** | 145: **PASS** |
| D8.4: `min_fresh_segments` ≥ 1 | 5: **PASS** | 4: **PASS** |
| D8.5, clamp (from 5 s, never 64,225 or 66,847) | 65,456–65,528: **PASS** | 65,043–65,522 (reported only) |
| **D8.5, R0447's band (65,508–65,561) on the from-5 s pair** | **65,456–65,528: FAIL**. The minimum is 52 below the band's floor | reported only |
| D8.7, the sides | tone and scale on the LEFT (Francesco) | — |
| D8.9, re-fetch | PASS | PASS |
| D8.10, FIFO depth | 568 µs (64 words): **PASS** | — |

`ring_short` is reported only (A2.2(2)): 4,735,516 on the scale and
1,874,754 on Kickstart.

### The D8.5 band failure, stated as it is

- **The reading.** The scale's from-5 s minimum, `rs_step_min5` = 65,456,
  lies below R0447's band. Its maximum, 65,528, and its end-of-run step,
  65,514 (the LISTEN line), lie inside it.
- **What R0447's band is.** Its figures are **end-of-run values**: the
  `rs_step` each R0447 LISTEN run printed when it finished (`06-R0447:13,16`
  65,508 and 65,561; `07-R0447:9,12` 65,508 and 65,541). They are not the
  extremes of a window.
- **What the clause compares.** D8.5, as ratified in ADR-0056 revision 4,
  compares the **extremes of a window** against that spread of end values.
  A2 made the clause readable (the from-5 s pair); it did not change what
  the clause compares.
- **The pre-declared rule.**
  - A2.3: "Every D8 item the A2 images print is read on them … A failure
    there is a failure. This re-read is the pre-declared rule, and no
    further exception is admitted on it."
  - D8's dispositions: "Failing items 2–6 or 9 sends the release back, and
    the DMA path does not ship (ADR-0048 D5's branch). The polled path
    stays as today."
- **So, as pre-declared, R0454 does not pass Gate 4.** The session does not
  excuse it. The disposition is Francesco's, and it waits for boot B's
  reading, which includes the R-PO band.
