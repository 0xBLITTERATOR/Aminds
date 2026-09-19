# R0470 — Gate 4, third sitting: the echo is gone, and now nothing arrives

**2026-09-18.** Image `r0470-kbd2`, prepared diskette, run by Francesco.
Capture: `docs/gate4/uart_sitting3_r0470-kbd2.txt`.

**Outcome: no characters — and for the first time the counters are flat at
zero.** That is not the same failure as sitting 2, and the difference is the
whole result.

---

## 1. The reading

| field | sitting 2 | sitting 3 | what changed |
|---|---|---|---|
| `kbd_present` | false | **false** | still no valid packet |
| `kbd_bad_sync` | **298 → 5,257**, climbing ~280 per 5 s | **0, flat over 140 s** | **the self-echo is gone** |
| `kbd_bad_frame` | 1 | **0** | no accidental `0xA1` window |
| `kbd_seq_gaps` | 0 | **0** | — |

**Sitting 2's fault is fixed.** The Pi was hearing its own console: every
`[R0449 KS]` status line, 281 bytes, arriving back on GPIO15 and being
correctly rejected. Francesco took the console adapter's TX off GPIO15 and
that stream stopped dead.

**And now the receive pin is silent instead.** Zero is a stronger reading than
it looks: a floating input usually collects noise and produces framing junk,
which would count as `bad_sync`. **Exactly zero across 140 seconds means the
line sat idle-high and quiet** — an input connected to nothing, or connected
to a transmitter that is not transmitting.

## 2. What this sitting excludes, by evidence rather than by assumption

- **"Nowhere to type" is excluded.** The loaded diskette's hash is
  `556d722ccd41a2dd…`, which matches `/tmp/wb13_kbd.adf` (the prepared copy,
  whose startup-sequence keeps the CLI open) and differs from the original
  `~/Amiga_Floppy/Wb13_1.adf` (`921ccb7e…`). The `1>` prompt was there.
- **The image is excluded.** Banner `r0470-kbd2` — the one carrying the
  keyboard diagnostic.
- **The Pi's receive path is excluded as a *defect*, though not as a
  *connection*.** It was proved working in sitting 2, when it framed and
  rejected 5,257 bytes of the Pi's own log. Nothing in the code changed since.
- **The machine is excluded.** R0374 and R0375 PASS, 3.32× real speed,
  `ratio=100` for 140 s, no throttling, audio with `underruns=0` and
  `window_drops=0`, R0469's `dsk_overflows=0 dsk_underruns=0` on every line.

## 3. What is left, and how to tell the three apart

Something between the RP2040's TX pin and the Pi's GPIO15 is not carrying
bytes. Three candidates remain, and **none of them needs the Pi to
distinguish**:

1. **The RP2040 is not transmitting** — unpowered, firmware not running, or
   the keyboard never enumerated (it is a USB *host*; if it cannot power the
   keyboard, nothing is ever encoded).
2. **The wire does not reach GPIO15** — the obvious candidate, since the one
   change between sittings was a wiring change.
3. **The grounds are not common** — the case that looks like a dead wire and
   is not.

**The cheapest test, and it takes the Pi out of the loop entirely:** connect
the **RP2040's TX to the console adapter's RX** (grounds common) and watch the
PC terminal at 115200 8N1 while typing. The firmware sends **STATUS attached**
as its first packet on link bring-up, then five bytes per key edge.

- **Bytes appear** → the RP2040 and its keyboard are fine, and the fault is
  candidate 2 or 3: the wire to GPIO15, or the ground.
- **Nothing appears** → the fault is candidate 1, upstream of the wire
  entirely, and the Pi was never going to see anything.

That single test splits the remaining space in half, and it can be repeated at
the desk without booting the Pi at all.

## 4. What this leaves untested — unchanged from sitting 2, and stated again

**Not one valid packet has ever reached the bridge**, so everything after it —
the model, the binding to CIA-A, the serial clocking into the guest — remains
unexercised. **R0470's own subject matter is still unproven on hardware**, and
*(read forward, 2026-09-19: it was proven at the FOURTH sitting and the release
is FROZEN. This sentence is kept because its premise — that nothing had
arrived — did not follow from the counters it rested on, and that mistaken
reading is the whole lesson of these three sittings.)*
the release is neither accepted nor refuted by this sitting.

What *is* proven, cumulatively across three sittings: the prepared diskette
boots to a live CLI (sitting 1, photographed); the UART receive path, the
per-frame poll this release installs, and the bridge's framing and rejection
accounting all work (sitting 2, measured); and the diagnostic added after
sitting 1 has now done its job twice — it told us the wire was live and wrong,
and then that it is quiet.

**Next: the desk test above — Francesco's, and it does not need the board.**

---

## 5. The follow-up desk test, 2026-09-18 — and it clears the RP2040

Run with the Pi out of the loop: RP2040 GP0 → an FTDI FT232R on
`/dev/ttyUSB0`, grounds common, 115200 8N1, read with `hexdump -C`.
Plugging and unplugging the USB keyboard produced **nine consecutive
well-formed packets**:

```
A1 07 04 00 A2   STATUS detached  seq 7
A1 08 04 01 AC   STATUS attached  seq 8
A1 09 04 00 AC   STATUS detached  seq 9
A1 0A 04 01 AE   STATUS attached  seq 10
A1 0B 04 00 AE   STATUS detached  seq 11
A1 0C 04 01 A8   STATUS attached  seq 12
A1 0D 04 00 A8   STATUS detached  seq 13
A1 0E 04 01 AA   STATUS attached  seq 14
A1 0F 04 00 AA   STATUS detached  seq 15
A1 10 04 …       cut mid-frame by Ctrl-C
```

**Verified computationally, not by eye:** marker `0xA1` on all nine,
checksum correct on all nine, XOR of all five bytes **zero** on all nine,
sequence **7→15 monotonic with no gaps**.

**What this proves.** The firmware transmits; the keyboard enumerates; the
5 V supply is adequate; the framing, the checksum and the SEQ machinery all
work; and `am_hid_mount` collapses a keyboard's three USB interfaces to
**one packet per edge** — the defect R0424 repaired after three STATUS
attached were seen for one keyboard on 2026-09-03.

**What it therefore excludes.** Sitting 3's silence is **not** the firmware
and **not** the power. The fault lies between the RP2040's TX and the Pi's
GPIO15: the wire, or the ground between the two boards.

**Two observations still outstanding, both cheap:**
1. Whether those nine edges came from nine physical plug/unplug cycles or
   from the keyboard **re-enumerating in a loop** — the signature of
   marginal 5 V. Read from the same capture: leave the keyboard plugged in
   and untouched; silence means healthy, continuing frames mean oscillation.
2. Whether **typing** produces `MAKE`/`BREAK`. This capture carries STATUS
   only. A link that emits mount edges but no key edges would be a fault in
   the HID report path, not in the link.
