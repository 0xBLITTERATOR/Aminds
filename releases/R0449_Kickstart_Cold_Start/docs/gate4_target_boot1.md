# R0449 — target session, boot 1 (`kernel8-r0449-kickstart.img`), 2026-09-11

**Capture:** `../tests/target/01-R0449_boot1_kickstart_target.log`, raw
UART as pasted by Francesco. Francesco also sent a photograph of the hand
screen; the file is to be committed next to the log when he supplies it.
His report: "riesco a vedere la mano con il floppy ma sono presenti dei
glitter e artefatti dinamici (si muovono)".

## The pre-declared acceptance, read

| # | criterion | reading | result |
|---|---|---|---|
| 4 | The scale plays clean | `fifo_empty_drains=0`, `max_drain_gap_us=23`, `underruns=0`, `half_pairs=0`, `ring_dropped=0`, one line per Amiga second (R0453) | **counters PASS; the ear report is pending from Francesco** |
| 5 | The opening line, the LED, ≥ 60 s at 1.00×, `throttled=0x0`, no failing step | banner with ROM size, sha prefix and reset PC `$00FC00D2`; LED transitions at frames 16 and 107; status lines t=5…65 s all `ratio=100` and `throttled=0x00000000`; no stop line | **PASS** |
| 6 | The hand screen, scrutinised pixel-wise against the host frame | the hand is there, with the host frame's shapes and colours (the label upside down, as the host shows it and as Francesco recalls the real A500). **But short horizontal streaks, 1–2 cache lines long (≈ 16–32 pixels), cover the left ≈ 45 % of the screen and the right edge, and they move. The host frame (`../tests/host/ks13_gated_lineFix_fr700_hand.png`) has none.** | **FAIL — the Platform Output path does not present what the model computes** |
| 7 | `fifo_empty_drains` does not increase from the t=15 s line on | 219 at t=10 s, 219 at every line from t=15 to t=65 s (`max_step_cck` = 97 from t=15 s, as the host predicted) | **PASS** |

## Finding G4T-F1: stale framebuffer cache lines in the paced presentation path

- **Symptom:** dynamic streaks the length of one or two cache lines. Their
  colours include ones the hand screen's palette does not have (faint
  green, purple and orange, and orange near the bottom). Those are
  earlier stages' pixels: R0436's eight bands end with orange at the
  bottom.
- **Diagnosis (HYPOTHESIS, strong):**
  - The framebuffer is Normal write-back memory (`mmu.c`).
  - The governor's per-field present (`gov_present_and_track`, since R0444)
    flips to the just-drawn half **without cleaning it to the PoC first**.
    `am_fb_rpi4_flush` is called only by the R0436 bands stage.
  - On Kickstart's static screen the pixel lines are re-written every
    field, stay resident in the cache, and never reach RAM. The GPU
    therefore scans out whatever an earlier stage left in RAM, and the
    streaks move as lines are evicted by chance.
  - This is the same symptom R0436's D4 recorded before it added the
    flush: "torn/stale streaks where eviction had not happened".
  - R0444's own coherency check was made on the bands stage, which
    flushes. R0444's spec §3 (the governor loop) omits the clean, although
    its §1.3 had adapted `am_fb_rpi4_flush` to the back half.
- **A second, smaller effect:** columns right of each line's units are
  never written by Kickstart's lines (the host frame shows them black), so
  they keep earlier content.
- **Owner:** a new release, **R0456 (presentation coherency)**. Manifest
  §28.3 applies: a validated Platform Output behaviour changes. *[Corrected
  2026-09-11 (R0456 Gate 2): §28.3's literal criteria here are "new
  technical specifications" and "new acceptance tests"; "a validated
  machine behavior changes" applies to Platform Output only by analogy.]* The
  continuous-display coherency choice (a per-field clean or a
  non-cacheable mapping) was named as open in `am_fb_rpi4.c`'s comment and
  never decided, so R0456 carries an ADR amendment for Francesco's
  ratification.
- **Confirmation offered in the same session:** two diagnostic images,
  built from research branches and never merged, with the back half
  cleaned before every flip.
  - `kernel8-r0456-diag-ks-clean.img` (785,272 B, sha256 `ab997f10…`):
    Kickstart, with both halves also cleared at the stage start. It prints
    `[R0456-DIAG]`.
  - `kernel8-r0456-diag-rpo-clean.img` (530,448 B, sha256 `331528ce…`):
    the R-PO stages with the clean, to measure its cost against
    `kernel8-r0449-main-rpo.img`.

R0449 does not freeze on this capture: Francesco holds a freeze until the
on-screen result is clean, which is his standing rule. Boot 2
(`kernel8-r0449-main-rpo.img`) is still owed.
