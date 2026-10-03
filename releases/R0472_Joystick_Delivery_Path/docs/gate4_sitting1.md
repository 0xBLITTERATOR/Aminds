# R0472 — Gate 4, sitting 1 (2026-10-03): the pad was never seen by the Pico

One sitting, run by Francesco. Image `r0472-joystick` (banner confirmed:
`kickstart=yes music=on stages=off disk=joy.adf`), the new machine of R0518.
Disk: Bubble Bobble, loaded as `joy.adf` (sha256 `782971fe0598be3e…`). Pico
firmware `aminds_kbd.uf2` (R0472's code: the freshly rebuilt image carries
the same gamepad symbols at the same addresses — `am_pad_report_to_sw`,
`g_pad_map`, `g_pad_mount`, `g_pad_sw`). Capture:
`docs/gate4/uart_sitting1_r0472-joystick.txt`.

## The cases, as reported

| # | case | outcome |
|---|---|---|
| J1 | the game starts | **yes** — Francesco attached the USB keyboard, pressed 1 to start stage 1, then swapped the keyboard for the pad (the Pico has one port) |
| J2/J3 | directions, diagonals | **no** |
| J4 | fire | **no** |
| J5 | release | **no** |
| J6/J7 | unplug, replug | **no** |

## What the capture says

**Not one packet reached the Pi from the pad.** The status line's
`kbd_packets` counts every valid packet of any type
(`src/hal/am_input_bridge.c:227`):

```
t=  5..40 s   kbd_packets   0     nothing attached
t=     45 s   kbd_packets  24     the keyboard: attached, keys, detached
t=     50 s   kbd_packets  32
t= 55..185 s  kbd_packets  33     FLAT for 130 s after the pad went in
```

with `kbd_bad_sync`, `kbd_bad_frame`, `kbd_seq_gaps` and `uart_rx_overruns`
at **0** throughout: the link is clean, so the wire and the Pi's receiver
are not the cause.

**Why zero is conclusive.** Every HID gamepad mount sends at least one packet
(`firmware/rp2040/src/main.c`, `tuh_hid_mount_cb`): an accepted pad sends
`DEV_STATUS` attached and then repeats it once per second
(`AM_PTR_STATUS_MS`), with samples at least every 8 ms; a refused pad — no
hat, fewer than two buttons — sends `DEV_STATUS` with reserved bit 2
(R-PAD1). So the capture would show packets climbing in either case. Flat at
33 means `tuh_hid_mount_cb` was **never called**: TinyUSB never mounted the
pad as a HID interface.

**What that leaves**, none of which R0472's code can change:

1. the pad is **not a HID device** — an Xbox-style pad in XInput mode uses a
   vendor class, not HID, and many generic pads have an X/D mode switch;
2. the pad did not **enumerate** at all on the Pico's port — not enough
   current for the pad (vibration motors, LEDs), or a pad that needs to be
   present at power-up;
3. the Pico was **not running R0472's firmware** — ruled out only if it was
   reflashed for this sitting.

The next sitting asks for the pad's make and model, whether it has a mode
switch, and whether it lights up on the Pico.

## A second finding: the new machine lost real time in the game

Not a joystick matter, and the reason it is recorded here: from t ≈ 50 s,
with the game running, **every** field was late (`late=250` per 5-second
window) and the lead fell steadily to **−3.4 s** at t = 185 s; `ratio` read
95–99 (it read 100 in the title screens). The audio's lead-corrected queue
moved by up to 364 pairs between fields (`q_dl_dmax5`, against ADR-0056
A3.5's 39/46 on a correct run), with 40,811 window drops — the
consequence of running late, not a separate fault.

This is the trigger R0518 recorded for **R-DN6** ("a board sitting shows the
50 Hz image losing real time"): R0518 measured +17 % host time against the
Reference. **It is not yet attributed**: Bubble Bobble has never run on the
board before, so it is unknown whether the pre-R0518 machine holds real time
in it. The next sitting runs the same disk on `r0472-ref`, built from the
commit just before R0518 (`e9217bda`), so one sitting settles it.

## The joystick on a PC, the same day: what it actually sends

Francesco's joystick is the **Speedlink COMPETITION PRO EXTRA USB**
(SL-650212-BKRD). Plugged into the development VM it enumerates as
`0079:181c` (DragonRise, "SPEEDLINK COMPETITION PRO / Game Controller for
Android").

**USB descriptors** (`lsusb -v`): full speed, bcdUSB 1.00, bus-powered,
**100 mA**, one interface of **class 3 (HID), subclass 0, protocol 0**
(NONE, the gamepad branch), an interrupt IN and an interrupt OUT endpoint of
64 bytes at 8 ms, a **123-byte** report descriptor. Every figure is within
the Pico's limits (`CFG_TUH_HID 4`, `CFG_TUH_ENUMERATION_BUFSIZE 256`).

**Report descriptor** (from the kernel's `report_descriptor`): Generic
Desktop / Gamepad; **15 buttons** (Button page 1–15, one bit each); a **hat
switch**, 4 bits, logical 0–7 with a null state; **four 8-bit axes** X, Y, Z,
Rz (0–255); two 8-bit Simulation controls (accelerator, brake); four
output reports on the LED page. By R0472's declared mapping (C-PAD1: a hat
and at least two buttons) the descriptor is **accepted**.

**What it sends** (the Linux joystick interface, read while Francesco moved
the stick and pressed the buttons):

| action | what changes |
|---|---|
| up, down, left, right | **axes X and Y only**, digitally: −32767 / 0 / +32767 in the kernel's scale, i.e. the logical extremes and centre |
| diagonals | X and Y together |
| the hat | **never moves** |
| fire buttons | buttons **0, 1, 3 and 4** in descriptor order (no button 2) |

**So two separate problems stand behind sitting 1's result:**

1. **The Pico never mounted the joystick** — not a mapping question:
   accepted or refused, a mount sends a packet, and none came. Cause still
   unknown; a cold-plug test (the joystick on the Pico before power-up) is
   the next discriminator.
2. **Even mounted, the joystick would not move the Amiga under C-PAD1**:
   its descriptor declares a hat, so the walk accepts it, but its stick
   drives X and Y and the hat stays in its null state. Making it work needs
   the reversible extension C-PAD1 names — reading the X/Y axes — which is
   Francesco's decision, with its threshold convention.
