# R0472 — Gate 4 sitting 3 (2026-10-03, evening): the joystick plays

Kernel `r0472-joystick` (R0519 machine, built 16:22, sha256 `9b2308e6…`), disk
Bubble Bobble as `joy.adf` (sha256 `782971fe…`, as in sitting 1). Pico firmware
`build-rp2040/aminds_kbd.uf2` with C-PAD3 (sha256 `b7de1f53…`). The Speedlink
Competition Pro alone on the Pico. Capture:
`gate4/uart_sitting3_r0472-joystick_abridged.txt` — **abridged by Claude**
(the SD register dump and directory listing dropped; status lines keep the
fields used here); the full capture is in the session transcript.

## Francesco's report

"The joystick is working very well!!" — the game played with the joystick.

## What the capture shows

- **Packets from the joystick throughout play**: `kbd_packets` 0 at t = 5 s,
  then rising with the stick to **518 at t = 215 s**, and flat while it rests
  (t = 155→160 s, 210→215 s: switch states are sent only when they change).
  **Zero link errors** for the whole run (`kbd_bad_sync`, `kbd_bad_frame`,
  `kbd_seq_gaps`, `uart_rx_overruns` all 0).
- `kbd_present=false` throughout, correctly: that field is the KEYBOARD's
  presence; the joystick is a switch device (DEV_STATUS, ADR-0034 A1).

## Criteria

| # | case | outcome |
|---|---|---|
| J1 | the game starts | yes |
| J2/J3 | directions, diagonals | **yes** (Francesco's report; packets track the stick) |
| J4/J5 | fire, release | **yes** (Francesco's report) |
| J6/J7 | unplug, replug | **yes** — Francesco, the same evening, in a further run on the same setup ("(J6/J7) are OK"); the fragment he sent (t = 60–95 s) shows `kbd_packets` flat at 18, then 22, 79, 156, 185 as play resumed, with zero link errors |

**All seven cases pass.** The release's stated board acceptance — "a guest played with a real gamepad"
(release document, *What remains Francesco's*) — **is met**.

## R-DN6, seen again and worse than in sitting 1

During play `ratio` sits at **94–96** and the machine falls steadily behind
real time: `lead_min_us` −1.26 s at t = 20 s (disk load), recovering to −0.03 s
at t = 40 s, then **−3.4 s at t = 100 s, −7.4 s at t = 185 s, −9.2 s at
t = 215 s**. Sitting 1 (R0518 machine, same disk) was −3.4 s at t = 185 s with
`ratio` 95–99. The workloads differ (sitting 1 had no input after the start;
here the game was played), so this is not a measurement of R0519 against
R0518. The comparison that attributes it is the pending A/B sitting
(`r0472-ref`, the pre-R0518 machine, against this image, same disk).
