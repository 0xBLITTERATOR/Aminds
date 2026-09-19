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

1. The Pi runs the R0471 Kickstart image and **its banner names it**.
2. The diskette boots to something that reads the joystick — a game, or
   Workbench for the buttons.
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
