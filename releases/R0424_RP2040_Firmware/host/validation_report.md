# R0424 (R-d) — On-Device Validation Report — for Francesco

**The hand-off.** The state machine, the packetizer, the Caps Lock
lock and the reset combo are proven host-side through the full
R-d → R-c loop (`test_rp2040_firmware`, in `verify` at 27,369/0). What
remains is the on-device USB path — and it needs the keymap first.

## UPDATE 2026-09-03 — the firmware could not send a keystroke

The keymap landed, and the build works (your `--fresh` invocation
below). What did not work was everything after it: `main.c`'s HID
report callback was a SKELETON, with the report-diff logic written out
as comments and one `if` whose body was empty. The device therefore
enumerated, sent STATUS attached, sent STATUS detached, and could never
send a single key. Rows 3, 4 and 5 of the table below could not have
passed for anyone.

That logic now lives in `src/am_hid_report.c`, outside the SDK-bound
file, with **22 host assertions** behind it (`test_am_hid_report`, in
`verify`): the held-key SET to make/break EDGE conversion, the fold of
HID's two Ctrl bits onto the Amiga's single Ctrl, the qualifier
ordering that makes Ctrl-Amiga-Amiga a chord, the rollover report that
must not be mistaken for "everything released", and the fact that slot
order inside a report means nothing.

**Rebuild the `.uf2` before you test.** The one you flashed on
2026-09-02 predates all of this.

## Blocking prerequisite: the keymap (RESOLVED)

R-d could not land `am_keymap.*` (the plan's "reuse wholesale" file is
not in the repo). Before the device can turn keystrokes into packets:
either drop your supplied `am_keymap.*` into `firmware/rp2040/src/` (it
must implement `am_keymap_hid_to_amiga`), or tell me to build it from
the AHRM keycode tables against the USB HID usage page. The state
machine and packetizer are ready for it.

## Build (your Pico SDK)

```
NO --> cmake -B build-rp2040 -S firmware/rp2040 -DPICO_SDK_PATH=/path/to/pico-sdk <-- NO
cmake -B build-rp2040 -S firmware/rp2040 \
  -DPICO_SDK_PATH=/home/francesco/pico/pico-sdk \
  -DCMAKE_C_COMPILER=/usr/bin/arm-none-eabi-gcc \
  -DCMAKE_ASM_COMPILER=/usr/bin/arm-none-eabi-gcc \
  --fresh
cmake --build build-rp2040        # -> aminds_kbd.uf2  (hold BOOTSEL, copy)
```

## The on-device checks (yours)

| Check | Expected | Observed | Pass? |
|---|---|---|---|
| Image builds with the SDK + keymap present | aminds_kbd.uf2 | | PASS |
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
