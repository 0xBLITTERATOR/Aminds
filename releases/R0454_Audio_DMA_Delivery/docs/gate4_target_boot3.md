# R0454 — Gate 4 target, boot 3: `kernel8-r0454a1-ks.img` (2026-09-11)

**Performed by Francesco** on the physical Raspberry Pi 4.
- **The image:** `kernel8-r0454a1-ks.img`, 798,824 B, sha256 `655a7d0e…`.
  It contains R0449, R0456 and R0454, with ADR-0056 Amendment A1.
- **The raw UART capture:** `../tests/target/03-R0454a1_boot3_ks_target.log`,
  as pasted, up to the t=20 s status.
- **The photograph:** `../tests/target/03-R0454a1_boot3_hand_photo.jpg`.
- **Francesco's words:** "tutto ok". He also reported: "prima della
  schermata del kickstart vedo una schermata bianca poi grigia e degli
  artefatti verdi. Vorrei che scomparissero." (Before the Kickstart screen
  he sees a white screen, then a grey one, and green artefacts, and wants
  them gone.)

## Verdict: NOT PASSED as pre-declared. The DMA path works; three reading items fail or cannot be read, for causes found below

### What works (read directly)

- **The DMA path runs on every stage with no fallback.** It uses channel 7,
  DMA-Lite. The pacing self-test passed at init. The re-fetch self-test
  passed at the first link (D8.9). There were 0 errors, 0 stalls, 0
  fallbacks and 0 quiesce timeouts, on every line.
- **The start-up tone** (R0438's stage) now reads `underruns=0`, against
  659 on the polled path, and `PWM_STA` shows no flags.
- **The scale (D8, the scale stage):** `dma_hold_episodes=0`,
  `dma_late_links=0`, `min_fresh_segments=5`, `max_producer_gap_us=41`,
  `fifo_empty_seen=0`, errors and stalls 0, and `PWM_STA(end)=0x600`
  (no GAPO, WERR, RERR or BERR). D8.2, D8.3 and D8.4 **PASS** on the scale.
- **D8.10, R-AD3's VERIFY:** FULL1→EMPT1 in 568 µs, against the ≈ 577 µs
  expected for 64 words. **The FIFO is 64 words; R-AD3 is discharged.**
  `fifo_full_seen=0` on every stage: the DREQ threshold is a level
  comparison, which keeps the FIFO near 7 words, not near full.
- **Kickstart:** ratio 100 in every window. The hand is clean on screen
  (photograph), as in R0456 boot 1. `max_producer_gap_us=11,420`, below
  D8.3's 27,700.
- **The polled path's clicks:** `fifo_empty_drains` stays at 0, against
  142 → 214 on the polled image (R0456 boot 1). **D8.1 PASS by ear:**
  Francesco, the same day, wrote "si i click prima della mano sono
  spariti" (yes, the clicks before the hand are gone). That is R0454's
  purpose.

### What fails or cannot be read, and why

**G4T-A1 — on Kickstart, D8.2 and D8.4 fail. The cause is the
instrument's own status prints.**
- The readings: `dma_hold_episodes` 0 → 1 → 2 → 3 and `dma_late_links`
  0 → 1 → 4 → 7 at t = 5, 10, 15 and 20 s; `min_fresh_segments` reads 0
  from t = 10 s on.
- **The mechanism:**
  - The Kickstart stage never ends, so the integration takes D8's
    snapshot at each 5 s status (`run_end()`), and the counters run on
    from the prime.
  - Each status prints **739 characters, 64 ms at 115,200 baud**. The
    status line, three D8 lines and the delivery line are all synchronous.
  - During those 64 ms the machine does not step, so the ring gets no new
    pairs. The whole queue holds **41.6 ms** (TARGET_FILL 2,304 pairs), so
    the chain runs dry once per print.
  - The t=5 s snapshot is taken before the first print, and it is clean.
    Every later snapshot adds exactly one episode, from the print before
    it.
- **Why it is not heard:** Paula is silent on these screens, so the hold
  repeats a silent pair. On a sounding stage, the same print would hold
  the last pair for the print's excess over the queue, about 24–32 ms.
- **The polled image** (R0456 boot 1) prints about 190 characters per
  status (about 16.5 ms, less than its queue). Its counter rose
  142 → 214 within [5, 10] s, which is G3-F1, and is flat from t = 10 s.
  That is consistent with the mechanism.
  *(Corrected 2026-09-11 from ADR-0056 A2's Gate 2 attempt 1, m-2: this
  said about 230 characters, 20 ms, and "stays flat", and gave the hold
  as about 20 ms.)*
- **So this is not a verdict on the delivery.** It measures the
  diagnostic prints the stage itself makes. The pre-declared window,
  [prime, run end], counted from the prime, cannot exclude them on a run
  that never ends.

**G4T-A2 — D8.5's `ring_short` clause is unattainable as defined.**
- ADR-0056 D8 defines `ring_short` as "calls where a free segment
  existed, fewer than N − 1 segments were queued, and the ring lacked a
  segment's worth". The code implements exactly that
  (`am_pwm_dma_rpi4.c`, the append loop).
- At steady state the chain frees a segment every 4.6 ms, and producer
  calls come every few µs. Almost every call between two appends finds a
  free slot and a ring below 256 pairs. The counter read 4,907,546 on the
  10 s scale, which was otherwise clean.
- D8.5 requires it "does not increase after the prime". No correct run
  can meet that. The counter does not measure what D8.5 means by it: the
  ring failing to keep up.

**G4T-A3 — D8.5's R0447-band clause cannot be read.**
- The clause applies "from 5 s after the prime". The instrument prints
  `rs_step_min`/`max` since the prime, so it includes the controller's
  first 5 s: 65,442 to 65,754 on the scale.
- The ±2 % reach is read and holds on the scale.
- On Kickstart the band is "reported only". There the controller reached
  its ±2 % limits: 64,267 and 66,847, during the prints.

### What is not assessed here

- **D8.6 (R-PO capacity)** and the R-PO stage: boot 4.
- **Right and left channels** (D8.7): not reported.

## The pre-hand screens (Francesco's report)

"A white screen, then grey, then green artefacts" before the hand. That is
not in any pre-declared item. Francesco wants it gone, so it is a finding,
**G4T-V1**.
- Is it faithful? Kickstart 1.3 signals its self-test progress with
  background colours. Are the green artefacts a model defect, or a
  presentation effect? One candidate is the register's step-granular field
  boundary: Copper-held steps of 68,000 CCK, about 300 rows, during
  exactly this phase.
- It is investigated against the host model's own frames and the
  Authorized sources before anything is changed. It goes into its own
  release (§28.3), not R0454.

## Disposition

- **R0454 does not freeze on this reading.**
- **G4T-A1, G4T-A2 and G4T-A3 are defects in D8's reading rule, which is
  ratified text.** Correcting them is an ADR-0056 amendment (A2),
  Francesco's to ratify:
  - a Kickstart window that excludes the stage's own prints;
  - a `ring_short` that counts a ring failing to keep up;
  - the band read from 5 s.
- **The data do not show a delivery defect:** 0 errors, 0 stalls, 0
  fallbacks, FIFO never empty, no GAPO. That is not a pass: the reading is
  re-taken on the amended instrument.
