# Final session, boot B: `kernel8-r0454a2-rpo.img` (2026-09-11)

**Performed by Francesco** on the physical Raspberry Pi 4.
- **The image:** 543,528 B, sha256 `226da9e5…`, from the same merged tree
  as boot A.
- **The raw capture:** `../tests/target/06-R0454a2_bootB_rpo_target.log`.

## Readings

| item | reading | verdict |
|---|---|---|
| D8.6 validity | `none` 133 ×4 flat; `throttled` 0x0 (32.6 → 38.4 °C); every `[run]` line reads `steps=26885971 cck=134784170` | VALID |
| **D8.6, capacity ≥ 115** | **122**; busy+output 125; overhead 0.03× | **PASS** |
| RTF-3, `+lut+audio` ≥ 125 | **125** | CLOSED, at the line |
| D8.2, R-PO +pacing | holds 0, late links 0, `fifo_empty_seen` 0, errors 0, stalls 0, `STA` `0x600` | **PASS** |
| D8.3 / D8.4, R-PO +pacing | 86 µs / 6 | **PASS / PASS** |
| D8.2–D8.4, the scale (a second reading) | 0/0/0, 39 µs, 5 | **PASS** |
| D8.5 clamp (from 5 s) | scale 65,460–65,529; R-PO 65,408–65,623. Neither reaches 64,225 or 66,847 | **PASS** |
| **D8.5, R0447's band (65,508–65,561), from-5 s pair** | **scale 65,460–65,529; R-PO 65,408–65,623** | **FAIL on both** |
| D8.9 / D8.10 | re-fetch PASS / 568 µs | **PASS / PASS** |
| R0375 (R0458's acceptance 4) | 3.40× (11.174 s) | inside 3.40–3.46× (edge) |

**End-of-run steps**, the statistic R0447's band is made of:
- scale: 65,514;
- R-PO paced: 65,512 (`rs_step=65512/65536`).

Both lie inside the band.

## An observation, not attributed: the image runs about 3 % slower

On an identical workload, `none` reads **133** here. It read 137 (R0456
boot 2) and 138 (R0454 boot 4) earlier the same day. busy+output and
capacity fall with it: 130 → 125 and 126 → 122. R0375 reads 3.40× on
both boots of this image, against 3.42–3.44× on the earlier images.

**The model's behaviour is unchanged.** The step and CCK counts are
identical.

**The single model change in this image cannot account for 3 %.** That
change is R0458's `cop_tick` HALTED test: one compare per CCK when Copper
DMA is on, and R0375's guest never reaches it, because it returns at the
DMA gate. Yet R0375 slowed too.

**The hypothesis, not evidence,** is an image-level layout shift (LTO).
ADR-0052 A1.3 already records one: −0.7 … −2.2 % between images, on the
host.

**Every pre-declared bar still passes,** but RTF-3 now sits exactly at
its line.

The register row for it has owner Platform Output. Its trigger is the
next R-PO image reading `none` ≤ 134, or `+lut+audio` < 125. The PMU
profile or a host A/B would then attribute the loss.

## Where R0454 stands

- **Every D8 item passes on both images,** on the scale, R-PO and
  Kickstart, **except D8.5's band clause.** That clause fails on the scale
  twice (boots A and B) and on R-PO.
  *[Corrected 2026-09-11, ADR-0056 A3 Gate 2 attempt 1 m-6: "every D8
  item passes" overstates. D8.1 (by ear) was not read on R-PO in any
  session: boot 4's D8.1 row quotes boot 3's Kickstart words, and this
  session's run sheet asked for no listening on boot B. D8.7 (the sides)
  was read on boot A only. Every item that was read passes, except D8.5's
  band clause.]*
- **Under the pre-declared rule** (A2.3, "no further exception"; D8's
  dispositions), R0454 does not pass Gate 4, and the DMA path would not
  ship.
- **The disposition is Francesco's.**

## Francesco's disposition (2026-09-11)

**"1 Regola alla lettera"**: the pre-declared rule applies as written.
- **The options he chose from** (the session's message, verbatim, recorded
  under ADR-0056 A3 Gate 2 attempt 1 m-5):
  > 1. **Regola alla lettera:** R0454 torna indietro, niente DMA, serve un
  >    A3 e un'altra sessione sul Pi.
  > 2. **Eccezione singola, registrata e motivata** (la mia
  >    raccomandazione): la clausola confronta statistiche diverse, quindi
  >    non indica un difetto dell'audio. R0454 viene rilasciato e un A3
  >    corregge il criterio per il futuro.

  He chose option 1, against the session's recommendation.
- **R0454 does not pass Gate 4.** D8.5's band clause failed on the scale
  and on R-PO, and A2.3 admits no further exception.
- **The DMA path does not ship** (D8's dispositions, ADR-0048 D5's branch).
  `main` keeps the polled path.
- **R0454 returns to its specification.** An ADR-0056 Amendment A3
  corrects D8.5's band criterion, which compares a window's extremes
  against a band made of end-of-run values. It follows the usual course:
  a blind Gate 2, Francesco's ratification, then a new target reading of
  every D8 item under the corrected criterion.
- The branch `release/r0454-audio-dma-delivery` keeps the DMA code, with
  A1 and A2, unmerged.
