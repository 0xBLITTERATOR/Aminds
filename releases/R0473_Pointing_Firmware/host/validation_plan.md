# R0473 — the bench: flashing the firmware, and the first mouse

**2026-09-19.** Written against the code and against the image this session
actually built. Read §1 before touching anything: it is short, and it is the
part that decides whether the sitting is worth taking.

---

## 0. What is different this time

**Both halves of the path now exist.** R0471 built the Pi side — model, bridge,
guards, all green. R0473 builds the transmitter, and the image **compiles**:
`build-rp2040/aminds_kbd.uf2`, 57,344 bytes, built here, no warnings.

So unlike every previous pointing instruction, **plugging in a mouse should now
produce something**. If it does not, that is a finding rather than a known gap.

**What has never been executed:** `main.c`'s mount branch and its service tick.
They compile and nothing runs them — no host test reaches that file. Everything
else in this release ran here, through the Pi's own decoder.

---

## 0.5 THE TWO ARTEFACTS — and the Pi image is the one these plans forgot

**There are TWO things to update, and flashing only the Pico does nothing.**

| artefact | what it carries | where it goes |
|---|---|---|
| `aminds_kbd.uf2` | **R0472 + R0473** — the firmware that *transmits* mouse and pad packets | the RP2040, over BOOTSEL |
| `kernel8.img` | **R0471** — the Pi side that *receives* them and moves the Amiga's pointer | the SD card's FAT boot partition |

*(Recorded rather than quietly fixed: the first version of this plan named
"the R0471 image" as a precondition and never told you to build or copy it.
A precondition without its gesture is the omission the bench-instruction rule
exists to prevent, and Francesco caught it by asking.)*

### Rebuild the Pi image

```sh
cd /home/francesco/projects/Aminds
cmake -B build-rpi4-kickstart -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom \
      -DAMINDS_IMAGE_NAME=r0474-waitdrain
cmake --build build-rpi4-kickstart -j4
```

**`-DAMINDS_IMAGE_NAME` is not optional.** It defaults to `unnamed-build`
(`src/hal/rpi4/CMakeLists.txt:174-176`), and an unnamed image is one whose
capture cannot be attributed — the rule you set after a reading was pinned to
the wrong boot. The banner must read:

```
=== Aminds IMAGE: r0474-waitdrain [...] ===
```

**If it says `r0471-pointing` you are running the image R0471 was accepted on, which lacks R0474's overrun counter; if it says `r0470-kbd2` you are running the KEYBOARD sitting's image**, which
has no pointing model at all and in which a mouse can do nothing whatever.

The ROM is read in place from `~/Amiga_ROM/` at configure time and never enters
the tree.

### Copy it, and mind the diskette

Copy `build-rpi4-kickstart/kernel8.img` onto the card's FAT boot partition,
replacing the one there.

**And replace the diskette too.** The card currently holds R0470's *prepared*
`Wb13_1.adf`, whose startup-sequence drops to a CLI — deliberately, for the
keyboard sitting. **A CLI has no pointer.** Copy the ORIGINAL
`~/Amiga_Floppy/Wb13_1.adf` to `/aminds/disks/Wb13_1.adf` (the name the loader
looks for) so the machine boots to **Workbench**, where a pointer, icons and a
menu bar exist to be moved and clicked.

*(The `.adf` is never committed and never edited in place — the original is
copied, never modified.)*

---

## 1. Flashing — power, and the one thing that must not be done

**The Pico is flashed over USB from the PC, not from the Pi.**

1. **Unplug the RP2040 from everything** — the Pi, the keyboard, the mouse.
   While flashing it must be connected to the PC alone.
2. Hold **BOOTSEL** on the Pico, plug its **micro-USB** into the PC, release
   BOOTSEL. It mounts as a USB drive named `RPI-RP2`.
3. Copy `build-rp2040/aminds_kbd.uf2` onto that drive. The Pico reboots by
   itself when the copy finishes; the drive disappearing is the success signal.

**The one hazard:** while the Pico is a USB *device* to the PC it cannot be a
USB *host* for the keyboard, and **it must not be powered from two sources at
once**. Do not leave a powered USB hub or the Pi's 5 V connected to the Pico's
VBUS while its micro-USB is in the PC.

---

## 2. The bench, once flashed: power, grounds, preconditions

| device | power | ground |
|---|---|---|
| **Raspberry Pi 4** | its own USB-C PSU | Pi pin 6 |
| **RP2040** | **5 V from the Pi**: Pi pin 4 (5 V) → Pico **VSYS** | Pi pin 6 → Pico **GND** |
| **USB mouse** | from the Pico's USB-A host port | via that port |

**Grounds must be common.** The Pi's pin 6 goes to any Pico GND; a
serial link without a shared reference reads noise instead of failing cleanly,
which is how R0470's third sitting looked like a dead wire.

**Do not also power the Pico over its micro-USB while it is fed from the Pi.**
One supply only.

**The signal wire, unchanged from the keyboard work:** Pico **GP0** (TX)
→ Pi **GPIO15** (pin 10, RXD0). The link is one-way; GP1 is unused. 115200 8N1.

**Which of these claims come from the project, and which do not — because you
check the silkscreen yourself and I cannot.**

- **From the code:** GP0 is uart0's TX and goes to the Pi's GPIO15, at 115200
  8N1 — `firmware/rp2040/src/main.c` states it in its own comment
  (*"GP0 is uart0's TX; it goes to the Pi's GPIO15 (RXD0), and the link is
  unidirectional, so GP1 is left alone"*) and sets the pin function explicitly.
  The Pi's GPIO15 = header pin 10 is its standard header, used unchanged since
  R0470.
- **NOT from the project:** the Pico's own header positions for **VSYS** and
  **GND**. Those are named by function above rather than by pin number,
  deliberately: on a Pico the usual positions are VSYS at pin 39 and a GND at
  pin 38, but that is ordinary board knowledge and not something this
  repository records or that I can verify from here. **Go by the silkscreen**,
  and by the labels, not by my numbers.

**Preconditions without which nothing exists, each checkable:**

1. **A USB mouse is plugged into the Pico before or after boot** — either works,
   because `DEV_STATUS` is repeated once per second, so a missed attach heals
   within a second.
2. **The Pi image is rebuilt and copied, per §0.5** — not merely "runs the
   R0471 image": without that step the Pi still runs R0470's keyboard image,
   which has no pointing model, and no mouse can do anything at all. The
   banner must read `r0474-waitdrain`.
3. **The diskette is the ORIGINAL `Wb13_1.adf`, per §0.5**, so the machine
   boots to Workbench and there is a pointer to move. R0470's prepared
   diskette drops to a CLI, which has none.
4. **The mouse must be a plain boot-protocol mouse.** A wireless dongle
   presenting itself as a composite device, or a gaming mouse in report
   protocol, is outside what this release parses.

---

## 3. What to do, and what each outcome means

| # | do this | expected |
|---|---|---|
| **A** | boot with the mouse plugged in | the Workbench pointer follows the mouse |
| **B** | move slowly, one centimetre | the pointer moves smoothly, not in jumps — this is the CPI residual working |
| **C** | move fast across the pad | it keeps up and does **not** coast after you stop |
| **D** | left-click an icon | it selects |
| **E** | hold the right button | the menu bar appears |
| **F** | **hold a key on the keyboard, then unplug the mouse** | the key **keeps repeating** — the mouse's unplug must not touch the keyboard. This is the release's main hazard and the one thing worth deliberately trying |
| **G** | plug the mouse back in | it works again within a second |

**Capture the whole UART session to a file even if everything works** — a clean
run is the baseline the next sitting compares against.

**If the pointer moves the wrong way or the axes are swapped**, that is a code
defect worth its own release, not a wiring fault: the routing is fixed in the
model and is testable here.

**If the pointer is too fast or too slow but otherwise correct**, that is
**not** a defect — it is `AM_MOUSE_DEFAULT_CPI`, declared as 1000 because a
boot-protocol mouse never states its resolution. A 400-CPI mouse will feel
2.5× fast. One constant changes it, and it is yours to set.

**If nothing moves at all**, the Pi's status line still carries the keyboard
counters; `kbd_bad_sync` climbing means bytes are arriving and being rejected,
while all-zero means nothing is arriving — the wire or the ground.

---

## 4. Outcome record

| case | outcome | notes |
|---|---|---|
| A | | |OK
| B | | |OK
| C | | |OK
| D | | |OK
| E | | |OK
| F | | |I can't run the tesh, an powered USB hub is needed 
| G | | |OK

**No row above has an expected value that is also the signature of a working
system.** R0470's plan had exactly one such row, it was mine, and it cost three
sittings.
