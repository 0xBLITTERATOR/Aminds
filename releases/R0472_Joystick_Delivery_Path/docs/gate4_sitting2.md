# R0472 — Gate 4 sitting 2 (2026-10-03, afternoon)

Kernel `r0472-joystick` rebuilt at 16:22 on the R0519 machine (880,492 B,
sha256 `9b2308e6…`, image check 40/0). RP2040 firmware `aminds_kbd.uf2`
rebuilt clean from `ae17b038` (sha256 `c27afdec…`, X/Y axes, C-PAD2).
Disk `joy.adf` on the card: *The Secret of Monkey Island* this time
(sha256 `6069fb51…`, printed by the board), not Bubble Bobble.

Capture: `gate4/uart_sitting2_r0472-joystick_abridged.txt` — **abridged by
Claude**: the SD controller's register dump and the directory listing are
left out, and each status line keeps only the fields this record uses. The
full capture is in the session transcript of 2026-10-03.

## What Francesco did and saw

- The **joystick alone** on the Pico, cold-plugged before power-on (his
  confirmation). At Monkey Island's "press Enter to start" nothing happened:
  with no keyboard attached Enter cannot arrive.
- He reports, separately: **with the keyboard or the mouse on the Pico in
  place of the joystick, everything works with the new firmware.**

## What the capture shows

1. **Not one packet from the Pico in 100 s** (`kbd_packets=0`,
   `kbd_present=false`, `kbd_bad_*=0`, `uart_rx_overruns=0`). Both of the
   firmware's mount paths for a gamepad send a packet (DEV_STATUS attached
   when the descriptor is accepted, DEV_STATUS unsupported when it is not,
   `firmware/rp2040/src/main.c`), so **`tuh_hid_mount_cb` was never called
   for the Competition Pro**. In TinyUSB 0.18 that callback fires only after
   the device's enumeration and the HID driver's SET_IDLE and report
   descriptor read all succeed (`lib/tinyusb/src/class/hid/hid_host.c`,
   `process_set_config`, `config_driver_mount_complete`); a failure at any
   step is silent. The firmware's own descriptor walk is not reached, so the
   X/Y change is not implicated, and keyboard and mouse working with the same
   image confirms it.
2. **R-DN6 again**, on a second title: during the disk load (t = 10–20 s)
   `ratio` 89–91 and the machine falls 1.26 s behind
   (`lead_min_us=-1257929`); afterwards its top speed on this title is
   102–103 % of real time, so it recovers slowly (−0.27 s at t = 100 s) and
   every field is late (`late=250`). Not attributed yet: the comparison on
   `r0472-ref` (pre-R0518) is still pending.

## Next

A diagnostic firmware (`build-rp2040-diag/aminds_kbd.uf2`, CMake option
`AMINDS_TUSB_LOG`, OFF by default) prints TinyUSB's log at level 2 and the
device-mount events on UART1 (GP4), a wire separate from the packet stream.
One short sitting with the joystick shows where enumeration stops.
