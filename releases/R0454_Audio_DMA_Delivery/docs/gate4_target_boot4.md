# R0454 — Gate 4 target, boot 4: `kernel8-r0454a1-rpo.img` (2026-09-11)

**Performed by Francesco** on the physical Raspberry Pi 4.
- **The image:** `kernel8-r0454a1-rpo.img`, 542,744 B, sha256 `6996d5c4…`.
  It was built from the same merged tree as boot 3 (R0449, R0456 and
  R0454 with A1), without the ROM: the configuration that ships.
- **The raw UART capture:** `../tests/target/04-R0454a1_boot4_rpo_target.log`.

## Readings against ADR-0056 D8 (pre-declared)

| D8 item | reading | verdict |
|---|---|---|
| D8.6 validity | `none` 138 ×4 flat; `throttled` 0x0 throughout (38.9 → 43.8 °C); every `[run]`/`[pacing run]` line `steps=26885971 cck=134784170` | VALID |
| **D8.6 R-PO**, capacity ≥ 115 (Francesco's bar) | **capacity 126**; busy+output 130; overhead 0.04× (reported) | **PASS** |
| D8.6, the informational comparison with R0449 boot 2 (valid, `none` ≥ 136) | capacity 127 → 126 (R0456 boot 2 read 125); `+lut+audio` 128 → 129; `none` 137 → 138 | no cost from R0454, within ±1 |
| RTF-3 | `+lut+audio` 129 ≥ 125 | stays CLOSED |
| D8.2 on R-PO +pacing | `dma_hold_episodes=0`, `dma_late_links=0`, `fifo_empty_seen=0`, errors 0, stalls 0; `PWM_STA(end)=0x600` | **PASS** |
| D8.3 on R-PO +pacing | `max_producer_gap_us=85` < 27,700 | **PASS** |
| D8.4 on R-PO +pacing | `min_fresh_segments=6` ≥ 1 | **PASS** |
| D8.2–D8.4 on the scale (a second reading) | holds 0, late links 0, `min_fresh` 5, gap 44 µs, `fifo_empty_seen` 0 | **PASS** (as in boot 3) |
| D8.5 | `ring_short` rises (38,808 on R-PO, 4,981,949 on the scale); `rs_step` 65,418–66,847 on R-PO, with the maximum at the +2 % limit; the band from 5 s cannot be read | not readable as written (G4T-A2, G4T-A3; see boot 3) |
| D8.9 | re-fetch PASS on every stage's first link | **PASS** |
| D8.10 | 568 µs (64 words) | **PASS**; R-AD3 discharged |
| D8.1, by ear | Francesco on boot 3: "si i click prima della mano sono spariti" (yes, the clicks before the hand are gone) | **PASS** |
| D8.7, sides | not reported | owed |

The polled path's own counters on R-PO +pacing: `fifo_empty_drains=0`,
`max_drain_gap_us=85`, `underruns=0`. The paced run holds real time
(`paced(throttle ON)=100`).

## Where R0454 stands after boots 3 and 4

- **The delivery itself shows no defect on any stage.** There were 0
  errors, 0 stalls and 0 fallbacks. The FIFO was never seen empty, no gap
  flag was set, and the self-tests passed.
- **D8.1, D8.3, D8.6, D8.9 and D8.10 pass. D8.2 and D8.4 pass on the
  scale and on R-PO.**
- **Open items:**
  - **G4T-A1:** Kickstart's D8.2 and D8.4, which the instrument's own
    64 ms status prints make fail;
  - **G4T-A2 and G4T-A3:** D8.5's two clauses, unreadable as written;
  - **D8.7:** the sides, by ear.
- G4T-A1 to G4T-A3 are defects in D8's ratified reading rule. The
  correction is **ADR-0056 Amendment A2**, Francesco's to ratify. After
  it, the Kickstart stage is re-read on the corrected instrument.
