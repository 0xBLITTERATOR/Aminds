# R0470 — Gate 4, second sitting: still no characters, and now we know why

**2026-09-18.** Image `r0470-kbd2`, prepared diskette, run by Francesco.
Capture: `docs/gate4/uart_sitting2_r0470-kbd2.txt`.

**The sitting failed and succeeded at the same time.** No character reached the
CLI — and the four counters added after sitting 1 named the cause in the first
five seconds, which is exactly what they were added for.

---

## 1. The reading

| field | value | what it says |
|---|---|---|
| `kbd_present` | **false**, throughout | no valid packet ever arrived |
| `kbd_seq_gaps` | **0** | no sequence break — because no sequence ever started |
| `kbd_bad_frame` | **1**, constant from t=5s | one 5-byte window began with `0xA1` by accident and failed validation; it never moves again |
| `kbd_bad_sync` | **298 → 5,257**, climbing steadily | **bytes are arriving** and none of them is a packet |

`bad_sync` counts bytes that arrive while the bridge hunts for the frame marker.
So the wire is **live**: `uart0_getc_nb` delivers, `kbd_input_poll` drains every
frame, `am_input_bridge_byte` frames and rejects. **The ingest path works.**

## 2. The measurement that names the cause

A keyboard is silent when nobody types. This stream was not: it climbed at the
same rate whether or not Francesco touched a key. That rate was measured against
the Pi's own output rather than guessed:

```
one [R0449 KS] status line, newline included : 281 bytes
bad_sync increments per 5 s window           : 280 271 270 272 269 270 280 280
                                               280 280 272 277 280 274 280 272 276
mean                                         : 275.5 bytes per window  (55.1 B/s)
```

**One status line, once every five seconds — which is exactly what this image
prints.** The 269–280 spread is the width variation of that same line
(`max_step_cck` 245 vs 138, the frame counter's digits, `temp_mC`'s digits).

**The Pi is hearing itself.** GPIO14 (TXD) is reaching GPIO15 (RXD): the console
log is fed back into the packet bridge, which rejects it correctly. Almost
certainly the USB-serial adapter capturing that very log, its TX wired to the
Pi's RX. **The console and the keyboard cannot share the receive pin.**

## 3. What this proves, and what it leaves untested

**Proved on hardware:** the UART receive path, the per-frame poll installed by
this release, the bridge's framing and its rejection accounting. Nothing between
the UART and the bridge is at fault, and the diagnostic added this morning does
precisely the job it was added for — it converted an undiagnosable sitting into
a measured one.

**Untested, and honestly so:** everything *after* a valid packet — the model,
the binding to CIA-A, the serial clocking into the guest. **Not one valid packet
has ever arrived**, so R0470's own subject matter remains unexercised. The
release cannot be accepted on this sitting, and it is not refuted by it either.

## 4. What must change — and it is not the software

- the RP2040's **TX → the Pi's GPIO15 (RXD)**, grounds common;
- **nothing** may connect the Pi's **GPIO14 (TXD)** to GPIO15;
- if the console capture uses a USB-serial adapter on those pins, **its TX must
  come off GPIO15** while the keyboard is wired.

Recorded in the validation plan's §1.2 so a third sitting cannot repeat it.

## 5. One incidental observation, recorded not hidden

The MUSIC stage read `q_dl_dmax5=258` on this boot, against 2–3 on the others.
That is register row 85's **confirmed** over-full paced start, not a new finding;
it is noted because this is the first time it has appeared on the MUSIC stage
rather than R-PO's. No action: the row already owns it, with its owner and
trigger.

**Next: a third sitting, after the wire is corrected — Francesco's alone.**
