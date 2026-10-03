# R0520 — board sitting 1 (2026-10-03, evening)

Kernel `r0520-joystick` (`build-r0520-joy-rpi4/kernel8.img`, 885,636 B, sha256
`2049115f…`, image check 40/0), Bubble Bobble as `joy.adf` (sha256
`782971fe…`, as in R0472's sittings), Pico firmware `b7de1f53…` (C-PAD3), the
Speedlink Competition Pro and the keyboard on the Pico. Capture:
`gate4/uart_board_sitting1_r0520-joystick_abridged.txt` — **abridged by
Claude** (the SD register dump and directory listing dropped; status lines keep
the fields used here); the full capture is in the session transcript.

## Francesco's report

"Collisioni OK": the game's sprite collisions work on the board.

## What the capture shows

- **R-DN9 confirmed on the board.** Collisions reach `CLXDAT` on the board
  image, which the R0518 and R0519 images never did.
- **ADR-0068's input path works on the board.** `kbd_packets` rises from 0
  (t = 45 s) to 1,455 (t = 330 s) as keyboard and joystick are used;
  `in_refused=0` throughout (the input queue never refused an event); zero
  link errors (`kbd_bad_sync`, `kbd_bad_frame`, `kbd_seq_gaps`,
  `uart_rx_overruns` all 0).
- **R-DN6, unchanged in kind.** During play `ratio` is 93–95 and the machine
  falls behind real time: `lead_min_us` −9.48 s at t = 215 s and −16.9 s at
  t = 330 s. R0472's sitting 3 (R0519 machine, same disk, also played) was
  −9.2 s at t = 215 s with `ratio` 94–96: R0520 adds about a point of `ratio`
  on the board, consistent with the host measurement (equal within noise). The
  workloads are human play and not identical, so this is an indication, not a
  measurement.
