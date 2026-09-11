# Target session run sheet — R0456 and R0454 (prepared 2026-09-11)

This is one sitting: four boots, in this order. The images are in
`~/aminds-target-images/` on Francesco's machine and are never pushed. Two
of them embed the Kickstart ROM (L1-d).

For every boot:
- copy the image to the SD card as `kernel8.img`;
- capture the UART from power-on with `sudo picocom --baud 115200
  /dev/ttyUSB0`, and paste the whole log;
- **boots 1 and 3:** take a photograph of the hand screen.

## Boot 1 — `kernel8-r0456-ks.img`

785,748 B, sha256 `4f1b77b7…`; R0449 + R0456. This is **R0456's
presentation.**
- **The bands:** eight steady stripes. They disappear when the scale
  starts.
- **The scale:** a steady **black** screen, with no flashing bands. The
  audio should be clean.
- **Kickstart:** the hand exactly as in the host frame, with **no
  streaks**. Take a photograph.
- **Audio in the ≈ 7 s before the hand:** the clicks are still expected
  here, because this image still has the polled audio.
- Let it run ≥ 60 s.

## Boot 2 — `kernel8-r0456-rpo.img`

530,252 B, sha256 `84957e5a…`. This is **R0456's cost** (ADR-0052 A1.3;
the bar is Francesco's, capacity ≥ 115). Let the run finish, until the
R0422 keyboard banner appears. The session reads:
- `none` ×4 flat;
- capacity;
- the paced line's `fifo_empty_drains` and `max_drain_gap_us`.

## Boot 3 — `kernel8-r0454-ks.img`

798,232 B, sha256 `2d28004e…`; R0449 + R0456 + R0454. This is **R0454's
audio via DMA on Kickstart.**
- **At start-up:** a line with the DMA channel, `LITE`, and the self-test
  result (both stages must PASS).
- **The scale:** clean.
- **The ≈ 7 s before the hand:** **the clicks should be gone.** This is the
  point of R0454: say what you hear.
- **The hand:** as in boot 1. Take a photograph.
- Each 5 s status line is followed by a `[R0454 KS]` line with the DMA
  counters.
- Let it run ≥ 60 s.

## Boot 4 — `kernel8-r0454-rpo.img`

542,186 B, sha256 `92d0ae65…`. This is **R0454's R-PO** (ADR-0056 D8.6)
and the one-shot FIFO timing (D8.10). Let the run finish.

**Report after each boot:** the log, what you saw, and what you heard. If
any boot prints `fallback=`, report it as it is: the reason is in the
line.

**The rule for boots 3 and 4, pre-declared (ADR-0056 A1.3).** These images
carry D7's rule 1 as ratified, before Amendment A1. A
`fallback=stall-rule-1-hold` line cannot tell A1's conflict (F2) from a
genuine stall. If it appears, it **voids that boot's DMA reading**: the
boot is neither a pass nor excused as F2, and its reading is re-taken on an
A1 build. A clean reading carries over to the A1 build, except D8.6 (R-PO
capacity), which A1.3 conditions on the Gate 5 image's diff.
