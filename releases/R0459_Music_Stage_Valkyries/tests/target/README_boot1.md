# R0459 — target boot 1 (`kernel8-r0459-ks.img`, 2026-09-11): the counters

The raw capture is `01-R0459_boot1_ks_target.log`.

- **The music stage, acceptance 3: PASS.**
  - `fifo_empty_drains=0`, `max_drain_gap_us=53`, `paced ratio=100`,
    `ring_dropped=0`, `underruns=0`, `PWM_STA(after)=0x601` (no GAPO,
    WERR, RERR or BERR);
  - `throttled=0x0` at 42.8–43.3 °C.
- **Determinism.** `produced=1660015` equals **exactly** the host run's
  sample count (1,660,015). The target played the same 29.95 s the host
  model produced.
- **Acceptance 2 (the ear) is owed:** Francesco's verdict on the theme,
  the tuning and time, the two sides, and clicks or gaps.
- **Recorded, not R0459's:** R0375 reads **3.21×** on this image. The
  earlier images read 3.40–3.44×, at a similar or lower temperature, and
  `throttled` is 0x0. See the register row "An unattributed ~3 % slowdown
  of the final image".
