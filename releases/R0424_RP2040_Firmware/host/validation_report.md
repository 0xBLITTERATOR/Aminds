# R0424 (R-d) — On-Device Validation Report — for Francesco

**The hand-off.** The state machine, the packetizer, the Caps Lock
lock and the reset combo are proven host-side through the full
R-d → R-c loop (`test_rp2040_firmware`, in `verify` at 27,369/0). What
remains is the on-device USB path — and it needs the keymap first.

## Blocking prerequisite: the keymap

R-d could not land `am_keymap.*` (the plan's "reuse wholesale" file is
not in the repo). Before the device can turn keystrokes into packets:
either drop your supplied `am_keymap.*` into `firmware/rp2040/src/` (it
must implement `am_keymap_hid_to_amiga`), or tell me to build it from
the AHRM keycode tables against the USB HID usage page. The state
machine and packetizer are ready for it.

## Build (your Pico SDK)

```
cmake -B build-rp2040 -S firmware/rp2040 -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build-rp2040        # -> aminds_kbd.uf2  (hold BOOTSEL, copy)
```

## The on-device checks (yours)

| Check | Expected | Observed | Pass? |
|---|---|---|---|
| Image builds with the SDK + keymap present | aminds_kbd.uf2 | | ☐ |
| USB keyboard enumerates | mount cb fires, STATUS attached sent | | ☐ |
| A keypress | one MAKE packet, correct Amiga raw code (keymap) | | ☐ |
| Caps Lock pressed once | one MAKE 0x62; the LED-off press later → BREAK 0x62 | | ☐ |
| Ctrl+Left-Amiga+Right-Amiga | exactly one RESET packet, no key storm | | ☐ |
| Unplug the keyboard | STATUS detached | | ☐ |
| The Pi (R-c) decodes the whole session | `bad_sync`/`bad_frame`/`seq_gaps` all 0 | | ☐ |

The R-d → R-c loop is already proven, so a failure here is USB-physical
(enumeration, keymap coverage) or wiring (UART baud/pins), not a
framing bug.

**I stop here. On-device validation is yours alone.**
