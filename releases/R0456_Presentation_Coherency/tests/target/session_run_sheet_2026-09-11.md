# Target session run sheet — R0456 and R0454 (prepared 2026-09-11)

This is one sitting: four boots, in this order. The images are in
`~/aminds-target-images/` on Francesco's machine and are never pushed. Two
of them embed the Kickstart ROM (L1-d).

For every boot:
- copy the image to the SD card as `kernel8.img`;
- capture the UART from power-on with `sudo picocom --baud 115200
  /dev/ttyUSB0`, and paste the whole log;
- **boots 1 and 3:** take a photograph of the hand screen.

## Boot 1 — `kernel8-r0456-ks.img` — DONE 2026-09-11, ALL OK (`../../docs/gate4_target_boot1.md`)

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

## Boot 3 — `kernel8-r0454a1-ks.img` (restaged 2026-09-11 with ADR-0056 A1)

798,824 B, sha256 `655a7d0e…`; R0449 + R0456 + R0454 with Amendment A1.
This is **R0454's audio via DMA on Kickstart.**
- **At start-up:** a line with the DMA channel, `LITE`, and the self-test
  result (both stages must PASS).
- **The scale:** clean.
- **The ≈ 7 s before the hand:** **the clicks should be gone.** This is the
  point of R0454: say what you hear.
- **The hand:** as in boot 1. Take a photograph.
- Each 5 s status line is followed by a `[R0454 KS]` line with the DMA
  counters.
- Let it run ≥ 60 s.

## Boot 4 — `kernel8-r0454a1-rpo.img` (restaged 2026-09-11 with ADR-0056 A1)

542,744 B, sha256 `6996d5c4…`, from the same merged tree as boot 3
(R0449 + R0456 + R0454 with A1), without the ROM. This is **R0454's R-PO**
(ADR-0056 D8.6) and the one-shot FIFO timing (D8.10). Let the run finish.

**Report after each boot:** the log, what you saw, and what you heard. If
any boot prints `fallback=`, report it as it is: the reason is in the
line.

**Boots 3 and 4 are A1 builds** (restaged 2026-09-11, after Francesco
ratified A1). The pre-A1 images are renamed `…-preA1-SUPERSEDED.img` in
`~/aminds-target-images/`; do not use them.
- **A `fallback=` line is now a real reading.** F2's false trip is gone, so
  any fallback means what its reason says.
- **Boot 4's composition is the one that ships.** The pre-A1 R-PO image
  was built from R0454's branch alone, without R0456's per-field clean.
  This one comes from the merged tree, so D8.6's capacity reading applies
  to the integrated image.
