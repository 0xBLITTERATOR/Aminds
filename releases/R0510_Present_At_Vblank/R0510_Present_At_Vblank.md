# R0510 — present at the display's vertical blank, scan out at 50 Hz

**OPENED 2026-10-01 at Gate 0**, out of R0509: the random horizontal lines
and the zone flicker Francesco sees on the board are the flip landing
mid-scan and the 50-on-60 Hz cadence beat — both Platform Output conventions
of ADR-0052 (D2 "residual tear … a refinement, not the acceptance"; M1
"50/60 judder is inherent"). The Reference machine is not touched: this is
the board's presentation of its output, in the platform substrate the two
trees share (Manifest §2.3.2).

## What is proposed (decision Francesco's — it refines two conventions he ratified)

1. **Flip at the vertical blank.** Keep own-the-scan-out (ADR-0052 D1) — the
   model's time is not locked to the display — but issue the "set virtual
   offset" so that it takes effect at the display's vertical blank, never
   mid-scan. The firmware's property interface offers the means (the
   framebuffer "set vsync" tag, which makes the firmware wait for vertical
   sync; alternatively the SMI/vsync signal — the D4 verify ADR-0052 named and
   never sat). Gate 0 sources the exact tag and its blocking behaviour before
   choosing; a blocking wait inside the field is a cost the governor must
   absorb without moving Amiga time (that is what the elastic audio and the
   presented-pair policy of ADR-0058 A2 exist for).
2. **A 50 Hz scan-out.** Pin an HDMI mode at 50 Hz in `config.txt`
   (`hdmi_group=1`, `hdmi_mode=19`, 1280×720 at 50 Hz, is the CEA mode every
   PAL-capable display accepts; the exact mode is Gate 0's to confirm against
   his monitor), so that each PAL field is shown exactly once. The cadence beat
   disappears; the framebuffer geometry (ADR-0058's mapping) is re-read for
   the new mode.

Both are presentation choices and are recorded as such (Platform Output
conventions, not machine behaviour). Acceptance is his eye on the board:
no stray horizontal lines on the fades at 0:35–0:38 and 0:56–1:03, no zone
flicker at 2:42, the `ratio` trace unchanged at 100.

## What is asked of Francesco

- Whether to proceed with (1) and (2) together, (1) alone, or neither (the
  conventions stand as ratified and the artefacts are accepted as the
  board's, disclosed).
- His monitor's acceptance of a 50 Hz mode, if (2): it is read from the
  firmware's EDID report at Gate 0, but a monitor that refuses 50 Hz shows
  nothing, and that is a sitting lost.

## Gate 0 closed, Gate 3 built (2026-10-02): R0510-B, the flip at the vertical blank

**Francesco proceeded with both items**: (2) sat on 2026-10-02 (`docs/board_sitting_2026-10-02/reading.md`:
the beat and the zone flicker gone, a stationary band at the top left) and the
probe for (1) returned the same day (same file: the tag blocks until the next
vsync, period 19.995 ms, response processed).

**The mechanism (Platform Output convention, refining ADR-0052 D2 — no
machine change):**

1. **Calibrate at the prime** (`vs_calibrate`, `main.c`): one blocking call
   for phase, ten more to measure the period over ten vsyncs (~220 ms once);
   if the response lacks bit 31 or the period is outside 40–66 Hz the image
   falls back to the immediate flip and says so on the UART.
2. **Defer the present** (`gov_present_gated`): a completed field marks its
   parity pending; drawing moves to the other half at once, as before; the
   machine's time and the governor's deadline arithmetic are untouched.
3. **Poll and flip at the predicted vsync** (`vs_poll`, from `ks_drain`
   every 32 steps and from the throttle loop): when the generic timer reaches
   the predicted vsync less `AMINDS_VSYNC_LEAD_US` (default 0), post the
   "set virtual offset". Lateness over 500 µs is counted, and the maximum kept.
4. **Re-anchor about once a second** (`VS_RESYNC_FIELDS` = 50): when the
   predicted vsync is at most 1.5 ms ahead, make one blocking call instead —
   it returns at the true vsync — refine the period over the true-to-true
   interval, flip at once. Cost ≈ 1 ms per second; a prediction that was
   already late costs one period (counted as `long_waits`).
5. **A field that completes while another is pending replaces it**
   (counted): the PAL field (≈ 19.97 ms) and the 50.0 Hz scan-out beat about
   once in 600 fields — ADR-0052 M1's remnant, now a dropped field rather
   than a torn one.

Status line gains `vs: period_us= flips= resyncs= late= max_late_us=
replaced= long_waits=`; the prime prints `[R0510B] vsync aligned,
period_us=…` or `tag refused: immediate flips`.

**Built:** `r0510b-bench` (`build-rpi4-kickstart/kernel8.img`, 874,836 B,
`logs/r0510b_build.log`; the six `-Wstringop-overflow` warnings are the
same six as `logs/r0510a_build.log`); boot-image check **40/0**
(`logs/r0510b_bootcheck.log`). Francesco's sitting: `NEXT_BENCH_SITTING.md` §3.

**Prediction to meet:** the band at the top gone at t = 155–190 and on the
strobing finale, `ratio` at 100, `late` near zero and `max_late_us` well
under the 800 µs blanking interval, `replaced` a few per minute. If a thin
band remains at the very top, the firmware applies the pan later than the
vsync instant: a second build with `-DAMINDS_VSYNC_LEAD_US=400` is the
one-variable follow-up.

## R0510-B WITHDRAWN as default (2026-10-02, third sitting) — back to Gate 0

The sitting was negative (`docs/board_sitting_2026-10-02/reading.md`, third
section): the top band worse, tearing inside the picture, the picture 0.77 s
behind the music. The counters give the two causes, both structural:

1. **A flip timed from inside the machine loop cannot hit a vblank.** The
   loop's step is one instruction; under a blit holding the CPU's bus cycle
   a step lasts up to 14 ms (`max_step_cck` 51,000), so the poll misses the
   vsync by up to a field in exactly the scenes that matter. This is the
   same fact Manifest v2.1 writes into ADR-0063 D1 (several barriers at one
   step boundary) — seen from the presentation side.
2. **The firmware's vsync tag returns ≥ 1.5 ms after the sync.** Anchoring
   on its return put the flip into the active scan-out and made every
   re-anchor wait a whole period, 20 ms a second: ratio 98, audio lead
   −767 ms.

**Done at once:** `AMINDS_VSYNC_ALIGN` option, default OFF — immediate
flips, R0510-A's behaviour; the code kept for the redesign; `r0510c-bench`
built (874,188 B, boot check 40/0, `logs/r0510c_*`). This is the image for
every sitting until R0510-B is redesigned.

**The redesign, and what it needs from Francesco.** The flip has to be issued
asynchronously at the predicted vsync, with the tag's latency measured at
boot (a binary search over the call instant: ≤ 10 calls, ≤ 200 ms). Two
ways to be asynchronous on this board, neither free:

- **A timer interrupt on core 0** (the generic timer's EL1 physical timer):
  the handler posts the "set virtual offset" if the main loop is not inside
  a mailbox transaction, else sets a flag the loop honours at once. With
  the firmware's default GIC routing this needs the GIC — the **source
  ruling** the Roadmap's SMP Substrate already waits for; with `enable_gic=0`
  in `config.txt` the legacy ARM_LOCAL routing applies, whose documentation
  in the admitted BCM2711 datasheet R0510-B's Gate 0 must verify (No
  Fabricated Knowledge: not assumed here).
- **Another core** running presentation — the Roadmap's *Components on
  Cores*, after the SMP Substrate; under v2.1 presentation is a
  line-granular process, so this is its natural home, and the tear is then
  solved where the architecture puts it.

Until one of these is in hand, R0510-B is **PARKED** at Gate 0 with the two
measured facts; the artefacts of R0510-A's stationary band stand disclosed
(ADR-0052 D2 "residual tear", refined by the 50 Hz mode). Francesco's
choice: the source ruling for an interrupt path now, or wait for the cores.
