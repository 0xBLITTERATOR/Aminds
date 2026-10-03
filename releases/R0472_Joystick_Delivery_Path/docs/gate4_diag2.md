# R0472 — Gate 4 diagnostic sitting 2 (2026-10-03, evening): C-PAD3

Pico only, diagnostic firmware with convention C-PAD3
(`build-rp2040-diag/aminds_kbd.uf2`, sha256 `15f11914…`), the Speedlink
Competition Pro cold-plugged, powered as on the bench (no hub). Capture:
`gate4/uart_diag2_pico_cpad3.txt` — **abridged by Claude** (the control-transfer
detail of enumeration, identical to diag 1, condensed; the repeated report
cycle condensed); the full capture is in the session transcript.

## Result

- Enumeration as in diag 1. The application driver `AM_CPRO` claims the
  interface (`addr=1 ep_in=81 size=64`), **sends no report-descriptor
  request**, and TinyUSB completes the configuration: `device mounted
  vid=0079 pid=181c`.
- **The joystick stays on the bus and sends reports**: 29 interrupt-IN
  transfers of 9 bytes each in the capture, every one `OK`, the first three
  decoded `sw=00` (stick at rest; the diagnostic prints only the first three).
  No panic, no detach.

## What it settles

**H2 is confirmed, H1 is excluded for this sitting's conditions**: with the same
power, the only change being the absent GET_DESCRIPTOR (Report), the device
stays connected. The drop in diag 1 was the device's own reaction to that
request, not a brown-out. C-PAD3 stays (its residual's trigger: "if H2, it
stays, recorded").

## Next

Part B on the bench: the normal firmware (`b7de1f53…`) with the Pi and a
joystick game — the switches reaching the Amiga (J2–J7 of sitting 1).
