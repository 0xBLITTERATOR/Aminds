# R0471 — validation plan, written against the code

**2026-09-19.** Written against the tree at the Gate 3 commit, and against
`firmware/rp2040/src/main.c` and `am_hid_report.c` **read for this purpose**,
not recalled.

---

## 0. Read this before touching the bench

**A USB mouse plugged into the RP2040 will produce nothing, and that is not a
fault.** The firmware cannot send a pointing packet at all:
`firmware/rp2040/src/main.c:81` rejects every HID instance whose protocol is
`!= HID_ITF_PROTOCOL_KEYBOARD`, so a mouse is never mounted, and
`am_hid_report.c` converts boot **keyboard** reports only.

R0471 builds the **Pi half** of the path. The transmitter is **R0473**,
registered and not yet opened. So:

- **The end-to-end acceptance — a guest tracking a real mouse — is NOT available
  yet.** It is R0473's to unblock, and it stays R0471's acceptance.
- **What IS available today is a complete test of everything R0471 built**, with
  the RP2040 replaced by a PC sending the same five-byte frames. That is §2
  below, it needs one sitting, and it exercises bridge → model → chipset →
  Kickstart for real.

Skipping straight to a mouse would spend a sitting on a silence whose cause is
already known and written down.

---

## 1. The bench: power, grounds, and what must already be true

Three devices. **Two supplies, three grounds, one signal wire.**

| what | supply | ground |
|---|---|---|
| **Raspberry Pi 4** | its own USB-C PSU, as always | Pi pin 6 (or any Pi GND) |
| **USB-serial adapter** (FT232R or similar) | powered by the PC over USB | adapter GND |
| **RP2040** | **not used in §2** — leave it disconnected | — |

**The ground between the Pi and the adapter must be joined.** A serial link
without a shared reference does not fail cleanly: the receiver reads noise, and
the capture looks like a defect in the code rather than in the bench.

**Do not power the Pi from the adapter, and do not feed 5 V into any Pi GPIO.**
The adapter must be set to **3.3 V logic**. The Pi's GPIO pins are 3.3 V and are
not 5 V tolerant; a 5 V TX line into GPIO15 can destroy the SoC.

**The one signal wire for §2:** adapter **TX** → Pi **GPIO15** (pin 10, UART0
RX). Nothing is connected to GPIO14; the Pi's own console output is not needed
for this test and, if the adapter's TX is left on GPIO15 while the Pi also talks,
the Pi hears its own log — which is exactly what produced 5,257 bad frames at
R0470's second sitting.

**Settings: 115200 8N1, no flow control.**

---

## 2. The test that can be run today — injecting frames the RP2040 would have sent

**What it proves:** every line of code R0471 added. The bridge's five new cases,
the SEQ-gap rule across both families, the model's phase expansion, the three
button surfaces, the D9 coherence, and the guest actually seeing a moving
pointer — all of it, with a PC standing in for the transmitter.

**Preconditions, each of which must be true or the test says nothing:**

1. The Pi runs the R0471 Kickstart image, **and its banner names it**. That is
   a precondition with a GESTURE, which the first version of this plan omitted:
   the image must be **rebuilt and copied to the card**, or the Pi is still
   running R0470's keyboard image, which has no pointing model at all.

   ```sh
   cd /home/francesco/projects/Aminds
   cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
         -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
         -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
         -DAMINDS_IMAGE_NAME=r0474-waitdrain
   cmake --build build-rpi4-kickstart -j4
   ```

   `-DAMINDS_IMAGE_NAME` is **not optional** — it defaults to `unnamed-build`
   (`src/hal/rpi4/CMakeLists.txt:174-176`), and an unnamed image is one whose
   capture cannot be attributed. Copy `build-rpi4-kickstart/kernel8.img` onto
   the card's FAT boot partition. The banner must read
   `=== Aminds IMAGE: r0474-waitdrain [...] ===`; if it reads `r0471-pointing` you are running the previously accepted image,
   which has no overrun counter; `r0470-kbd2` is the keyboard sitting's.
2. The diskette boots to a Workbench screen or a CLI, so there is something on
   screen whose pointer can move.
3. `kbd_present` may read `false` and that means nothing here — no STATUS
   attached is being sent. **`false/0/0/0` is also the signature of a healthy
   link**; R0470's Gate 4 was costed three sittings by a plan that said
   otherwise, and this plan will not repeat it.

**The frames.** Five bytes each: `A1 SEQ TYPE ARG CHK`, with
`CHK = A1 ^ SEQ ^ TYPE ^ ARG`, so the XOR of all five bytes is `0`. SEQ must
increment by one per frame and wrap at `0xFF`; **a skipped SEQ is a deliberate
test, not an accident** (case E).

| case | frames | what must happen on screen |
|---|---|---|
| **A — motion right** | `PTR_DX` (`0x05`) with ARG `0x20` (+32 counts), repeated 20× | the pointer travels right, smoothly, about 3.2 inches of mouse travel worth |
| **B — motion left and up** | `PTR_DX` ARG `0xE0` (−32) and `PTR_DY` ARG `0xE0`, interleaved | it travels back and upward; **no jumps** |
| **C — the left button** | `PTR_BTN` (`0x07`) ARG `0x01`, then ARG `0x00` | a click lands where the pointer is — a menu opens, an icon selects |
| **D — right button** | `PTR_BTN` ARG `0x02`, then `0x00` | Workbench shows the menu bar (the right button is the menu button) |
| **E — a deliberate SEQ gap while the button is held** | `PTR_BTN` ARG `0x01`; then a frame with SEQ skipped by 2 | the button **releases** — the gap rule clears both families, and no motion is invented |
| **F — detach with a button held** | `PTR_BTN` ARG `0x01`, then `DEV_STATUS` (`0x09`) ARG `0x00` | the button releases; an unplugged mouse cannot strand one |
| **G — the keyboard still works throughout** | type at the CLI between the frames above | keystrokes still arrive — the two families share one link and one SEQ stream, and this is the ≈21.7 % duty exposure accepted at ratification |

**Capture the whole UART session to a file**, and keep it even if everything
works: the counters on the status line are the only evidence of what the link
did, and a clean run is the baseline the next sitting compares against.

**What a failure would mean, stated in advance so the sitting is not spent
guessing:**

- **Nothing moves and `kbd_bad_frame` climbs** → the frames are malformed; check
  the checksum arithmetic before suspecting the Pi.
- **Nothing moves and every counter stays flat** → nothing is arriving; the wire
  or the ground, not the code.
- **Motion happens but in the wrong direction** → the routing table, and it is a
  code defect worth a release.
- **Motion happens on the wrong axis** → JOY0DAT's byte order; also code.

---

## 3. What this plan deliberately does NOT claim

- **It does not accept the release.** Acceptance is *a guest tracking a real
  mouse*, and that needs R0473's firmware. §2 is strong evidence that everything
  downstream of the wire is right; it is not the thing itself.
- **It measures nothing about cadence.** The field hook's sustained rate under
  load, on the shipping image, is Gate 4's measurement and is owed by ADR-0033
  D3's fired trigger. It cannot be taken from an injection test, whose input
  rate is a person's typing speed into a terminal.
- **It says nothing about the joystick** — but that is now a scope note, not a block. **R0472 is built and green** (`releases/R0472_Joystick_Delivery_Path/`), and its own bench plan covers the pad. One flash exercises all three families, so if you are sitting down with the board anyway, take that plan too.

---

## 4. Outcome record

| case | outcome | capture | notes |
|---|---|---|---|
| A | | | |
| B | | | |
| C | | | |
| D | | | |
| E | | | |
| F | | | |
| G | | | |

**No row in this table has an expected value that is also the signature of a
working system.** That sentence is here because R0470's plan had exactly one
such row, it was mine, and it cost three board sittings.
