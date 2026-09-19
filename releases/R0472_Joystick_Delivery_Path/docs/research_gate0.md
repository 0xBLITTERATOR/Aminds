# R0472 — Gate 0: the joystick's Pi half is already built, and its firmware half is the hard one

**2026-09-19.** Written by reading the code and the Pico SDK, not by recalling
what earlier releases were expected to leave behind.

---

## 1. The first finding, and it shrinks the release

**Everything the joystick needs on the Pi side already exists and is already
tested.** R0471 built one model for both device classes, because
`am_chipset_pot_pins` writes all four pot pins in a single store and two
per-port instances would clobber each other. The switch device came with it.

| what the joystick needs | state | read from |
|---|---|---|
| four direction switches → the four port pins | **built** | `am_pointing_model.c:149-169`, `present_switch` |
| button 1 → CIA-A PA6/PA7 | **built** | `:239-241`, through `am_chipset_fire_pins` |
| button 2 → pin 9, the pot pin | **built** | `:204-206`, index `sw_port*2 + 1` |
| the `SW_STATE` wire bits → pins, with polarity | **built** | `:156-168`, the inversion in one place |
| attach/detach **per device class** | **built** | `:321-327`, ARG bit 1 selects the class |
| the empty port's posture | **built** | `:130-140`, and tested |
| the held-direction count after a reset | **built, bounded, registered** | acceptance item 8 |

And the host oracle already exercises the joystick specifically: *"joystick
button 1 pulls PA7 low"*, *"ARG 0x02 releases it — the two device classes
detach separately"*, *"its four switch pins read 1 — an open switch"*, and the
held-direction case across `am_chipset_reset`
(`tests/machine/test_pointing_model.c:263-321`).

**So R0472 is a FIRMWARE-ONLY release.** Its Pi half is delivered, and its
release document should not pretend otherwise.

---

## 2. The second finding, and it is the whole difficulty

**There is no USB boot protocol for a gamepad.** The interface protocol enum has
exactly three values (`tinyusb/src/class/hid/hid.h:70-72`):

```c
HID_ITF_PROTOCOL_NONE     = 0,
HID_ITF_PROTOCOL_KEYBOARD = 1,
HID_ITF_PROTOCOL_MOUSE    = 2
```

A gamepad or joystick therefore enumerates as **`HID_ITF_PROTOCOL_NONE`** — and
that is precisely the branch R0473's mount callback refuses, **correctly**:
`tuh_hid_set_protocol` is documented as supported only for a boot interface, so
NONE is the one case that branch must not touch.

**Consequence: R0472 cannot reuse R0473's shape.** R0473 was easy because the
boot mouse report is a fixed five-byte layout the SDK even declares as a struct.
A joystick has no such guarantee: its report layout is whatever its **report
descriptor** says, and two gamepads need not agree on anything — axis count,
axis width, signed or unsigned, hat switch encoding, button ordering.

**The route TinyUSB offers** is `tuh_hid_parse_report_descriptor`
(`hid_host.h:88`), with the descriptor delivered to `tuh_hid_mount_cb` as its
third argument — which this firmware currently ignores as `(void)desc`. There is
also a `hid_gamepad_report_t` (`hid.h:205`), but **that is TinyUSB's own
device-side convention and binds no real device**; treating it as a layout a
gamepad will send would be exactly the unsourced assumption this project keeps
paying for.

---

## 3. What that means for scope, stated before Gate 1 rather than during it

The Amiga needs **four switches and two buttons** — six bits. A modern gamepad
offers two analogue sticks, a hat, triggers and a dozen buttons. So the release
carries a **mapping decision** that is a convention, not a fact: which physical
control becomes "forward".

**This is architecture-adjacent and it is Francesco's**, in the way the
controller ports were: it decides what a user's hardware does. The candidates,
so the decision is a choice and not an invention:

1. **The hat switch (D-pad)** → the four directions. Closest to an Amiga
   joystick, and what a period game expects.
2. **The left analogue stick, thresholded** → the four directions. Necessary for
   pads without a usable hat, and it introduces a **threshold**, which is a
   second convention (where does "pushed" begin?).
3. **Buttons 1 and 2** → the two fire buttons, by index. Which physical buttons
   those are differs per pad.

**A fourth option exists and should be named:** support **only** devices whose
descriptor yields a hat and two buttons, and refuse the rest loudly, rather than
guess. Narrow, honest, and much cheaper to validate.

---

## 4. The open questions Gate 1 must answer, not assume

1. **Is `tuh_hid_parse_report_descriptor` usable here at all?** It is declared
   `TU_ATTR_UNUSED` and its output is `tuh_hid_report_info_t`, which reports
   report IDs and usages — **not** field offsets. Whether that is enough to
   locate a hat and two buttons in an arbitrary report, or whether a real
   descriptor walk is needed, is Gate 1's to establish **by reading the
   parser**, not by hoping.
2. **Which mapping**, per §3 — Francesco's.
3. **What a refused device does.** Silence is the R0470 trap: a user plugs in a
   pad, nothing happens, and nothing says why. A refused device should be
   *observable*, and the link already has a mechanism — `DEV_STATUS` — though
   saying "refused" through it needs a spare bit and the amendment reserves
   bits 2-7.

---

## 5. What this release does NOT need, recorded so Gate 1 does not rebuild it

- **No ADR.** ADR-0034 Amendment A1 already ratified `SW_STATE`, its bit
  assignment, and `DEV_STATUS`'s class bit. R0472 carries no new packet type —
  condition C-12 of an earlier Gate 2 fixed that, and it still holds.
- **No change to `am_packetizer.c`, `am_packet.h`, the bridge, or the Pi
  model.** All were built type-agnostic or class-aware already.
- **No second mount tracker beyond a third instance**, on R0473's precedent:
  `am_hid_mount_t` holds no device class, so a `g_pad_mount` costs one variable.

---

## 6. The honest estimate

R0473 was small because the boot mouse layout is fixed and sourced. **R0472 is
not that release.** Its difficulty is entirely in one question — turning an
arbitrary HID report descriptor into four switches and two buttons — and the
cheapest correct answer may well be §3's fourth option: support the narrow,
verifiable case and refuse the rest visibly.

**Gate 1 should not begin until Francesco has chosen the mapping**, because
every acceptance criterion depends on it.
