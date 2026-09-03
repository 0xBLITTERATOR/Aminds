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
compile with the model, zero-diff (ADR-0008).

**UPDATE 2026-09-03 — the image now carries a bring-up stage, and the
first row of the table below is done.** Two things had to change before
any of the rows underneath it could be observed at all.

1. The image would not build: `main.c`'s `am_machine_t` size assertion
   had been stale for eleven releases, because it lives in the cross
   build and nothing ran it. Repaired, and the assertion now runs inside
   host `verify`.
2. `kernel_main` never called the driver. It ran R0374, then R0375, then
   halted, so the Pi decoded nothing no matter what arrived on GPIO15.
   The image now ends in the standalone smoke test this report already
   asked for: every decoded packet printed as it arrives, and the bridge
   counters printed on an idle timer so silence is distinguishable from
   a hang.

That stage is a HARNESS. Binding the keyboard into a running Amiga —
the poll site and the event boundary — is still R-e and is not done.

## The UART-ingest check (yours)

Wire the RP2040 TX → Pi GPIO15 (RXD0), 115200 8N1 (packet contract §1).
With `kbd_input_init(model)` called once and `kbd_input_poll()` in the
loop (this wiring into a running machine is R-e; for a standalone
smoke test, `kbd_input_bridge()` exposes the counters):

| Check | Expected | Observed | Pass? |
|---|---|---|---|
| Image builds under the cross toolchain | kernel8.img produced | **410,467 bytes, all 16 static checks PASS (2026-09-03)** | PASS |
| Link up: RP2040 sends STATUS attached | bridge decodes 1 packet, `present` true | | PASS|
| A keypress on the USB keyboard | one MAKE, then one BREAK on release, correct raw code | | PASS |
| `bad_sync` / `bad_frame` after a minute of typing | 0 (a clean on-board trace) | | PASS |
| Unplug the USB keyboard | STATUS detached, release-all, `present` false | | PASS |
| Ctrl-Amiga-Amiga (once R-d sends RESET) | one RESET event, no SDR byte | | PASS |

## VALIDATED 2026-09-03 — all six checks PASS

Francesco confirmed the table complete. One honest note on the last
row: when these marks were first entered, R-d could not yet emit a
RESET packet at all — the combo was physically unreachable on the
validation keyboard (see R0424's report) — so that row could not have
been observed then. It is now genuinely backed: with the repaired
firmware, Ctrl + left Windows + Menu produces one RESET packet on the
wire, and the bridge routes it through `on_reset` into the keyboard
model, never as an SDR byte.

R0422's bare-metal validation is therefore COMPLETE and the release
proceeds to its Gate 5 freeze. Binding the keyboard into a running
Amiga — the poll site and the event boundary — remains **R-e** and is
not part of this release.

## If the ingest check fails

The decoder is proven, so a failure here is UART-physical: baud
mismatch (IBRD/FBRD in `uart0.c`), wrong GPIO/pull, or the RP2040 not
yet sending (R-d). `bad_sync` counting up with no valid frame is the
signature of a baud or framing mismatch, not a decoder bug.

**I stop here. The bare-metal validation is yours alone.**
