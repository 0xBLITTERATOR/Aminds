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

**The descriptor itself is available** — it arrives at `tuh_hid_mount_cb` as
the third argument, which this firmware currently ignores as `(void)desc`.
TinyUSB also offers `tuh_hid_parse_report_descriptor` (`hid_host.h:88`), and
§4.1 records what happened when it was read: **it is not enough**, and this
release must walk the descriptor itself. The sentence is left pointing forward
rather than recommending a route the same document disproves.

There is also a `hid_gamepad_report_t` (`hid.h:205`), but **that is TinyUSB's
own device-side convention and binds no real device**; treating it as a layout a
gamepad will send would be exactly the unsourced assumption this project keeps
paying for.

---

## 3. What that means for scope, stated before Gate 1 rather than during it

The Amiga needs **four switches and two buttons** — six bits. A modern gamepad
offers two analogue sticks, a hat, triggers and a dozen buttons. So the release
carries a **mapping decision** that is a convention, not a fact: which physical
control becomes "forward".

**DECLARED, not deferred.** This record first called the mapping *"Francesco's,
in the way the controller ports were"* — and the controller ports were
**declared** under the ratification's authority, with him as owner and one word
enough to reverse them. The same applies here: a convention about his hardware
is a decision to take and record, not an input to wait for. The declaration is
in the release document; the alternatives are kept below because §7.5 wants the
rejected ones visible, not because the question is open.

> **The hat switch and the first two buttons, by descriptor order. Every other
> device refused, and the refusal observable.**

The four cardinals of a hat **are** four switches, so the mapping is an identity
rather than an interpretation — Historical Fidelity first (§7.3) — and its
diagonals close two switches at once, exactly as an Amiga joystick does, under
CC-35.

**Rejected, with what each would cost:**

1. **The left analogue stick, thresholded** — the one option serving pads with
   no usable hat, and what a word from Francesco would add. It needs a
   **threshold** no source states: a number invented and thereafter defended.
2. **Buttons by physical position** — a descriptor gives order, never position.
3. **Best-effort support for any pad**, guessing an unfamiliar layout —
   rejected outright: its acceptance could not be stated honestly, and a wrong
   guess moves a guest's joystick on its own.

---

## 4. The open questions Gate 1 must answer, not assume

1. ~~Is `tuh_hid_parse_report_descriptor` usable here at all?~~ **ANSWERED, by
   reading it — and the answer is NO, which enlarges this release.**

   `tuh_hid_report_info_t` is, in full (`hid_host.h:50-58`):

   ```c
   typedef struct {
     uint8_t  report_id;
     uint8_t  usage;
     uint16_t usage_page;
     // TODO still use the endpoint size for now
   //  uint8_t in_len;      // length of IN report
   //  uint8_t out_len;     // length of OUT report
   } tuh_hid_report_info_t;
   ```

   Three fields, and the two that would have helped are **commented out with a
   TODO**. So the SDK parser answers *"there is a report, its top-level usage
   is Game Pad"* and says **nothing whatever about where the hat or the buttons
   sit inside the report's bytes** — which is the only thing this release needs
   from it. The header states the consequence itself, at `:87`: *"For
   complicated report, application should write its own parser."*

   **So R0472 owns a HID descriptor walk**: usage pages, usage minimum/maximum,
   report size, report count, and input items, accumulated into bit offsets.
   That is a real parser with a real state machine, and it is **the single
   largest piece of work in the Platform Input milestone's firmware side** —
   larger than anything R0473 contained.

   **It is also, mercifully, pure and total**, which means it is host-testable
   in full: a descriptor is a byte array in and a field map out. It goes in its
   own module, and `main.c` gets the call — the rule R0424 broke and R0473
   held.

   **A THIRD CONFIRMATION, and it yields a normative rule.** The SDK parser
   advances with a bare `desc_report += size` (`hid_host.c:752-753`), `size`
   being the raw 2-bit field of the item prefix. **That field does not encode a
   byte count directly**, and TinyUSB's own *builder* proves it inside the same
   header: `HID_REPORT_ITEM(data, tag, type, size)` emits the prefix followed by
   `HID_REPORT_DATA_##size`, where `_0` is nothing, `_1` one byte, `_2` a
   `U16_TO_U8S_LE` pair — and **`_3` is `U32_TO_U8S_LE`, four bytes**
   (`hid.h:594-600`). A search of both files finds **no translation anywhere**.

   So their parser under-advances by one byte on every four-byte item and
   desynchronises for the rest of the descriptor. **This is not presented as an
   SDK defect to be reported**: the parser only reads usage, usage page and
   report id at collection depth 0, where it may never meet one, so it is
   harmless for what TinyUSB uses it for. It is fatal for what this release
   needs, and it is the third independent reason the walk must be ours.

   **The rule it yields, and R0472's walk must carry it:** the item prefix's
   size field means **0, 1, 2 or 4 bytes**, with the encoded value 3 meaning
   four. Sourced from TinyUSB's builder rather than from the USB HID
   specification, which is absent from this repository — the same disposition
   R0473 used for the boot mouse layout, and named here for the same reason.
2. ~~Which mapping~~ — **declared at §3**, owner Francesco, reversible with one
   word. It was never an input only he could supply.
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
arbitrary HID report descriptor into four switches and two buttons — and §4.1
closed off the cheap answer: the SDK's parser cannot say where a field sits, so
the walk is this release's to write.

**The narrowing is what keeps it tractable.** Supporting only a hat and two
buttons means the walk must locate two things, not model an arbitrary device,
and it means acceptance is a sentence a sitting can confirm or refute.

**Gate 1 is in progress**, the mapping having been declared rather than waited
on.
