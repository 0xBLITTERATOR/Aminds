# R0424 (R-d) — On-Device Validation Report — for Francesco

## VALIDATED 2026-09-03 — all seven checks PASS

Francesco re-flashed the repaired image and re-tested the reset row:
**Ctrl + left Windows + Menu produces exactly one RESET packet, no key
storm.** With the other six checks already passing, the on-device
validation of R0424 — and of R0422's UART ingest alongside it — is
COMPLETE, and both releases proceed to their Gate 5 freezes. The
history below is kept as the record of how the two defects this
validation found were reached.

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

## UPDATE 2026-09-03 (later) — the reset combo was physically unreachable

You reported the reset row KO: no `RESET` line ever appeared on the Pi.
The cause is not the logic — the whole chain was re-run host-side and
emits exactly one RESET in every ordering — it is the **keyboard**.

Your keyboard's bottom-right block is AltGr, Fn, Menu, Ctrl: there is
**no right Windows key**. Right Amiga was reachable only from HID
modifier bit 7 (Right GUI), a bit your keyboard can never set. Ctrl
(`0x63`) and Left Amiga (`0x66`) arrived; Right Amiga (`0x67`) did not,
so the combo never completed and no RESET was ever emitted. Every host
test stayed green because the old combo test injected `0x67` straight
into the state machine — an event this hardware cannot produce.

**The repair.** The Menu / Application key (HID usage `0x65`) now
carries Right Amiga. It is the only key in that block with no Amiga
equivalent — AltGr is the Amiga's Right Alt `0x65` and Italian typing
needs it, and Fn never reaches the host at all. Right GUI still maps to
Right Amiga too, so a full-size keyboard is unaffected. This is an
adapter accommodation for a PC form factor, not a claim about Amiga
hardware; it is recorded as such in `am_keymap.c` and in the release
document.

**The regression net.** `test_rp2040_firmware` now drives the combo
from the bytes a USB keyboard actually sends — HID boot report →
`am_hid_report` → `am_keymap` → state machine → packetizer → the Pi
decoder — with Right Amiga arriving from a key slot, the only way your
keyboard can produce it. `test_am_keymap` and `test_am_hid_report`
gained their own cases. All three fail if the Menu mapping is removed
(mutation-checked). Full `verify` green: **143/143 ctest, 0 failures**.

**Rebuild and re-flash the `.uf2` before re-testing this row** — the
image on the board is from 21:00 and predates the fix.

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
cmake --build build-rp2040  # -> aminds_kbd.uf2  (hold BOOTSEL, copy)
```

## The on-device checks (yours)

| Check | Expected | Observed | Pass? |
|---|---|---|---|
| Image builds with the SDK + keymap present | aminds_kbd.uf2 | | PASS |
| USB keyboard enumerates | mount cb fires, STATUS attached sent | | PASS |
| A keypress | one MAKE packet, correct Amiga raw code (keymap) | | PASS |
| Caps Lock pressed once | one MAKE 0x62; the LED-off press later → BREAK 0x62 | | PASS |
| Ctrl+Left-Amiga+**Menu** | exactly one RESET packet, no key storm | | PASS|
| Unplug the keyboard | STATUS detached | | PASS |
| The Pi (R-c) decodes the whole session | `bad_sync`/`bad_frame`/`seq_gaps` all 0 | | PASS |

The R-d → R-c loop is already proven, so a failure here is USB-physical
(enumeration, keymap coverage) or wiring (UART baud/pins), not a
framing bug. The reset row's failure on 2026-09-03 was exactly that:
keymap coverage, not framing.

Note the changed reset row: on **your** keyboard the combo is Ctrl +
left Windows + **Menu** (the context-menu key, between AltGr/Fn and the
right Ctrl). On a keyboard that has a right Windows key, that one still
works too.

**I stop here. On-device validation is yours alone.**
