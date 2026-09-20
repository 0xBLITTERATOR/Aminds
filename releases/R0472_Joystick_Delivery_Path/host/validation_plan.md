# R0472 — the bench: the third device family, on the same wire

**2026-09-19.** Written against the code and against the image this session
built. **Read §1 first**: it is what tells a refused gamepad apart from a broken
one, and without it a sitting can be spent on a device that was never going to
work.

---

## 0. What is new

The firmware now carries **three** families on one link: keyboard, mouse, and —
new here — a gamepad, reaching the Amiga's controller port as four switches and
two buttons. The image is the same one: `build-rp2040/aminds_kbd.uf2`, rebuilt,
63,488 bytes, no warnings.

**The Pi side needed no change at all.** R0471 already delivered and tested the
joystick's whole machine half; this release only gives it something to listen
to.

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

## 1. Which gamepads work, and how to tell a refusal from a fault

> **R0472 supports a pad whose HID report descriptor declares a HAT SWITCH
> (D-pad) and at least TWO BUTTONS. Anything else is refused.**

That is a declared convention, not a limitation discovered late: the hat's four
cardinal directions **are** four switches, so the mapping is exact rather than
interpreted, and the alternative — thresholding an analogue stick — would need a
"how far is pushed" number that no source states. It is yours to overturn with
one word, and what a word costs is written in the release document.

**The honest part, and the reason this section exists.** A refused pad is
announced **on the wire** (a `DEV_STATUS` packet with a reserved bit set), but
**the Pi ignores reserved bits by the contract's own rule**, so nothing on the
status line will say *"that pad was refused"*. Registered as **R-PAD1**.

**So, practically:** if a pad does nothing at all, the likeliest cause is that
it has no hat switch in its descriptor — not that the wiring or the code is
broken. **The cheap discriminator is a second pad with a real D-pad.** If that
one works, the first was refused; if neither works, the fault is elsewhere and
§3's outcomes apply.

**Two things that are NOT supported**, said plainly so they are not read as
bugs: the analogue sticks, and any pad presenting itself through a proprietary
protocol rather than HID (most modern console controllers do this over USB).

---

## 2. The bench: power, grounds, preconditions

Unchanged from the mouse sitting, and repeated rather than cross-referenced,
because a bench instruction that sends you to another document is one you will
run from memory.

| device | power | ground |
|---|---|---|
| **Raspberry Pi 4** | its own USB-C PSU | Pi pin 6 |
| **RP2040** | **5 V from the Pi**: Pi pin 4 (5 V) → Pico **VSYS** | Pi pin 6 → Pico **GND** |
| **USB gamepad** | from the Pico's USB-A host port | via that port |

**Grounds common; one supply only.** Do not feed the Pico from the Pi *and*
from its micro-USB at the same time. The signal wire is Pico **GP0** (TX) → Pi
**GPIO15** (pin 10, RXD0), 115200 8N1 — from the firmware's own comment, not
from memory. **The Pico's VSYS and GND positions are ordinary board knowledge,
not something this repository records: go by the silkscreen.**

**Preconditions:**

1. **The Pi image is rebuilt and copied, per §0.5** — not merely "runs the
   R0471 image". Without that step the Pi is still running R0470's keyboard
   image, which has no pointing model, and **nothing you do here can work**.
   The banner must read `r0474-waitdrain`.
2. **The diskette is the ORIGINAL `Wb13_1.adf`, per §0.5**, so the machine
   reaches Workbench — or a game that reads the joystick. R0470's prepared
   diskette drops to a CLI, which has no pointer and no menu bar.
3. The pad is plugged into the Pico. Before or after boot both work: the
   attach is re-announced once per second.
4. **A pad with a D-pad**, per §1.

---

## 3. What to do

| # | do this | expected |
|---|---|---|
| **A** | push the D-pad up, down, left, right | the guest sees forward, back, left, right |
| **B** | push a **diagonal** | **two** directions at once — what a real Amiga joystick does |
| **C** | release to centre | everything opens; nothing stays held |
| **D** | press button 1 | fire |
| **E** | press button 2 | the second button (pin 9) |
| **F** | **unplug the pad while holding a key on the keyboard** | the key **keeps repeating** — the three families have three separate presence trackers, and this is the cross-family hazard |
| **G** | **unplug the pad while moving the mouse** | the mouse keeps working, for the same reason |
| **H** | plug the pad back in | it works again within a second |

**Capture the whole UART session**, clean run or not.

**If directions are rotated by one** — up gives forward-right, say — that is the
hat's logical base, and it is a code defect with its own host test (**D5**),
not a wiring fault. Tell me which pad and it is one fix.

**If a direction sticks when you release to centre**, that is the null position
being misread — also code, also tested here (**D6**).

---

## 4. Outcome record

| case | outcome | notes |
|---|---|---|
| A | | |
| B | | |
| C | | |
| D | | |
| E | | |
| F | | |
| G | | |
| H | | |

**No row above has an expected value that is also the signature of a working
system** — except the refusal case of §1, which is called out there precisely
because it *is* ambiguous, and given its own discriminator rather than left to
be guessed at the bench.
