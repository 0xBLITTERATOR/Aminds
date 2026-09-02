# R0422 (R-c) — On-Hardware Validation Report — for Francesco

**This is the hand-off.** The decoder, the resync, the recovery rules
and the event mapping are all proven on the host
(`test_input_bridge`). The one thing that cannot be host-tested is that
the RPi4's UART0 physically receives the bytes the RP2040 sends. That
check is yours, on the board. This template is for you to fill.

## What is already established (no hardware)

- `cmake --build build --target verify` → **27,355 / 0**, including the
  packet-decoder suite.
- The reference codec round-trips; every raw code 0x00–0x7F decodes
  identically; garbage resyncs; corrupt frames recover; SEQ gaps and
  detach both release-all; SEQ wraps clean.

## Build the bare-metal image (your toolchain)

```
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
cmake --build build-rpi4 --target verify        # the static image checks
# -> build-rpi4/kernel8.img  (+ src/hal/rpi4/config.txt onto the SD boot part.)
```

R0422 added `kbd_input.c` and `am_input_bridge.c` to that build; they
compile with the model, zero-diff (ADR-0008). **NOTE: the driver now passes a freestanding syntax-check inside verify (Gate 2 fixed a missing <stddef.h> that had shipped uncompiled); the full IMAGE link I could not build — no cross toolchain, and it is your hardware domain — so the
bare-metal COMPILE is the first thing to confirm.**

## The UART-ingest check (yours)

Wire the RP2040 TX → Pi GPIO15 (RXD0), 115200 8N1 (packet contract §1).
With `kbd_input_init(model)` called once and `kbd_input_poll()` in the
loop (this wiring into a running machine is R-e; for a standalone
smoke test, `kbd_input_bridge()` exposes the counters):

| Check | Expected | Observed | Pass? |
|---|---|---|---|
| Image builds under the cross toolchain | kernel8.img produced | | ☐ |
| Link up: RP2040 sends STATUS attached | bridge decodes 1 packet, `present` true | | ☐ |
| A keypress on the USB keyboard | one MAKE, then one BREAK on release, correct raw code | | ☐ |
| `bad_sync` / `bad_frame` after a minute of typing | 0 (a clean on-board trace) | | ☐ |
| Unplug the USB keyboard | STATUS detached, release-all, `present` false | | ☐ |
| Ctrl-Amiga-Amiga (once R-d sends RESET) | one RESET event, no SDR byte | | ☐ |

## If the ingest check fails

The decoder is proven, so a failure here is UART-physical: baud
mismatch (IBRD/FBRD in `uart0.c`), wrong GPIO/pull, or the RP2040 not
yet sending (R-d). `bad_sync` counting up with no valid frame is the
signature of a baud or framing mismatch, not a decoder bug.

**I stop here. The bare-metal validation is yours alone.**
