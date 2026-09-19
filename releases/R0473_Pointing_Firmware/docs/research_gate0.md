# R0473 — Gate 0: what the RP2040 firmware is, and what a mouse needs from it

**2026-09-19.** Every statement below was produced by reading the file it
names, in this session. The firmware is 6 modules and one SDK glue file; all of
it was read.

---

## 1. The finding that opened this release

**The RP2040 cannot transmit a pointing packet, and a mouse is inert at the
first callback.**

`firmware/rp2040/src/main.c:80-82`:

```c
if (tuh_hid_interface_protocol(dev_addr, instance)
        != HID_ITF_PROTOCOL_KEYBOARD) {
    return;   /* not a keyboard: no STATUS, and no reports requested */
}
```

The early return skips `tuh_hid_receive_report`, so a mouse is never even asked
for its first report. Nothing downstream can compensate: no report arrives to be
converted.

`am_hid_report.c` compounds it — it is a **boot keyboard** converter by
contract, its header saying so in its first line and its structures being a
modifier bitfield plus six concurrently-held usages.

**Consequence, which is R0471's:** that release's Gate 4 cannot run. Its Pi-side
path is complete, green and guarded, and it has nothing to listen to.

---

## 2. What does NOT have to change, verified rather than assumed

This is the useful half of the sweep, because it bounds the release.

| piece | state | read from |
|---|---|---|
| `am_packetizer.c` | **no change** — `am_pkt_encode(frame, p->seq, out.type, out.arg)` is entirely TYPE-agnostic | `am_packetizer.c:14-28` |
| `am_kbd_out_t` | **no change** — it is `{uint8_t type; uint8_t arg;}`, already generic enough to carry any of the nine types | `am_kbd_state.h:34-37` |
| the SEQ counter | **no change, and it must not change** — one running counter in `g_pk`, shared by both families, which is exactly what the Pi's family-independent gap rule assumes | `am_packetizer.c:8`, `:22` |
| the UART sink, the pin mux, 115200 8N1 | **no change** | `main.c:141-145` |
| `am_keymap.c`, `am_kbd_state.c` | **untouched** — keyboard-only logic | — |
| `include/aminds/am_packet.h` | **already carries the five types** — R0471 added them, and the firmware includes this header verbatim across the two codebases | `am_packet.h:22-31` |

**So the release is a new producer, not a new pipeline.** That is the smallest
correct shape (§6.5), and it is available only because the packetizer was built
TYPE-agnostic in R0424.

---

## 3. What must change, and the one thing that must NOT be reused

1. **A second branch in `tuh_hid_mount_cb`** for `HID_ITF_PROTOCOL_MOUSE`,
   which requests reports for that instance.
2. **A boot-mouse report converter**, the sibling of `am_hid_report.c`: pure,
   total, host-testable, taking the boot mouse report and emitting displacement
   and button events.

   **THE LAYOUT IS NOT YET SOURCED, AND THIS RECORD WILL NOT PRETEND IT IS.**
   An earlier sentence here read *"the boot mouse report (USB HID 1.11,
   Appendix B.2) is button bits in byte 0, then signed X and Y"*. **No USB HID
   specification exists anywhere in this repository** — `docs/references/`
   holds the three SD Association PDFs and nothing else, verified by search —
   so that citation pointed at a document nobody here can open, which under
   §6.4 is the same defect as a citation that does not carry its claim. It is
   **withdrawn as a citation** and kept only as a statement of what is
   believed. *(`am_hid_report.h` cites "USB HID 1.11, Appendix B.1" for the
   keyboard report and inherits the same exposure; that one is R0424's and is
   not repaired here, but it is named so the next reader knows.)*

   **Dispositioned on R0458's precedent**, the one this milestone already uses
   for the absent RKRMs — name the absent corpus, name what is reachable
   instead, and say plainly what it settles. What is reachable is **TinyUSB
   itself**, at `/home/francesco/pico/pico-sdk/lib/tinyusb/`, which the firmware
   already compiles against. That is **not the specification**, but it is the
   implementation this firmware is actually built on, which is a stronger
   warrant for a parser than either memory or an unreadable citation. Owner:
   Platform Input; trigger: a USB HID specification entering the corpus, which
   would settle it properly.

   **AND IT WAS READ, THIS SESSION** — `src/class/hid/hid.h:293-301`,
   *"Standard HID Boot Protocol Mouse Report"*:

   ```c
   typedef struct TU_ATTR_PACKED {
     uint8_t buttons;  /**< buttons mask for currently pressed buttons */
     int8_t  x;        /**< Current delta x movement of the mouse. */
     int8_t  y;        /**< Current delta y movement on the mouse. */
     int8_t  wheel;    /**< Current delta wheel movement on the mouse. */
     int8_t  pan;      // using AC Pan
   } hid_mouse_report_t;
   ```

   **FIVE bytes, not three — and the difference is a real trap, not trivia.**
   The classic boot triple is buttons/x/y; TinyUSB's structure carries wheel
   and pan after it. A device may therefore send **3, 4 or 5 bytes**, so the
   converter must honour a SHORT report rather than reject it — precisely the
   discipline `am_hid_report_feed` already applies on the keyboard side
   (*"`len` shorter than 8 is honoured rather than rejected"*). A parser that
   demanded five bytes would silently drop every mouse that sends three, which
   is the largest class of cheap mice.

   **Aminds uses `buttons`, `x` and `y`. `wheel` and `pan` have nowhere to go**
   — the Amiga's controller port has no scroll axis — so they are read and
   discarded deliberately, which is a statement this record makes so that a
   later reader does not "fix" their absence.
3. **The CPI → Amiga-count conversion with its residual and its cap**
   (A1.2(15)): `acc += delta * 200; out = clamp(acc / cpi, -127, +127);
   acc -= out * cpi`, the clamp applied to the **residual** after `out` is
   subtracted, `acc` an `int32_t`, and the cap at `4 × 127 × cpi`. **This
   arithmetic has already been wrong once**, by a factor of 200 — the fifth
   blind Gate 2 found a cap that would have pinned the mouse at 1.59 in/s
   against a design point of 32 — so it is specified here and tested on the
   host, never eyeballed.
4. **An unconditional report floor**: a sample at least every 8 ms while a
   device is attached, moving or still (A1.2(16)).

   **The firmware has NO time source today** — `main()` is
   `for (;;) { tuh_task(); }` and nothing reads a clock. So this requirement
   introduces a timebase, which is a real change to the loop and is named here
   rather than discovered at Gate 3. **`board_millis()` is the one to use**:
   it is declared at `tinyusb/hw/bsp/board_api.h:100`, and the firmware
   **already links `tinyusb_board`** (`firmware/rp2040/CMakeLists.txt`), so it
   costs no new dependency. The SDK's own `to_ms_since_boot(get_absolute_time())`
   (`pico/time.h:66`, `:87`) would work equally and adds `pico_time`; the BSP
   call is preferred only because it is already there.
5. **`DEV_STATUS` repeated once per second** while attached (A1.2(13)), which
   is what makes a lost attach self-healing within a second.

**`am_hid_mount` MUST NOT be reused for the mouse, and this is the release's
main hazard.** Its own header states what it is: *"which HID interfaces are
keyboards, and when the DEVICE as a whole appears and disappears."* It collapses
one keyboard's several interfaces into one STATUS pair. Feeding mouse interfaces
into the same counter would make a mouse's presence part of the **keyboard's**
presence — and since *"every STATUS detached makes the Pi release all held
keys"*, unplugging a mouse would release every key the user was holding. That is
the exact defect R0424 was opened to repair after Francesco saw three STATUS
attached for one keyboard on 2026-09-03.

**BUT THE REMEDY THIS RECORD FIRST PROPOSED WAS WRONG, AND THE CORRECTION IS
THE USEFUL PART.** It said the pointing device *"needs its own mount tracker,
or a parameterised one"*. Then `am_hid_mount.c` was read, all 89 lines, and it
contains **no notion of a keyboard whatever**: it is slots of
`(dev_addr, instance)`, a `count`, and two functions returning the
none-to-one and one-to-none edges. The keyboard-ness lives **entirely in the
caller**, which simply never adds a non-keyboard interface.

**So the mouse needs neither a new module nor a parameter. It needs a SECOND
INSTANCE of the same type** — `static am_hid_mount_t g_mouse_mount;` beside
`g_mount` — and `am_hid_mount.c` is not edited at all. That is smaller than
either option originally offered, it keeps one tested implementation instead of
two, and it preserves the header's contract exactly: each instance answers
"is this class of device present" for its own class, which is what the type
always was. The hazard was real; the shape of the fix was invented before the
file was read.

---

## 4. The open question this record does not answer

**Whether TinyUSB delivers the mouse's reports in BOOT protocol is not decidable
from this tree.** `tusb_config.h` sets `CFG_TUSB_RHPORT0_MODE (OPT_MODE_HOST)`,
`CFG_TUH_ENABLED 1`, `CFG_TUH_HID 4` and one hub tier, and says nothing about
protocol selection; the behaviour lives in the Pico SDK's TinyUSB, which is
**not in this repository** — `PICO_SDK_PATH` is supplied by Francesco at build
time (`firmware/rp2040/CMakeLists.txt:12`).

It matters, because a mouse reporting in **report protocol** sends a
device-defined layout that a boot-report parser would misread — inventing
motion rather than failing cleanly.

**ANSWERED, by reading the SDK Francesco actually builds against.**
`hid_host.h:94-95` states it in the header's own words: *"Device will be
initialized in Boot protocol for simplicity. Application can use
set_protocol() to switch back to Report protocol."* And
`tuh_hid_set_default_protocol` exists to *"modify the default protocol for
next enumeration"*.

**So boot protocol is the default, and a boot-report parser is correct as the
firmware stands.** The risk this question was raised about — a mouse reporting
in report protocol and a boot parser inventing motion from a device-defined
layout — does not arise by default.

**The explicit call stays anyway, and for a reason that is not the original
one.** `tuh_hid_set_protocol(dev_addr, idx, HID_PROTOCOL_BOOT)`
(`hid_host.h:106`, `HID_PROTOCOL_BOOT = 0` at `hid.h:147`) states the
assumption in the code rather than leaving it resting on an SDK default that a
future version could change silently (§7.2). **There is no sequencing hazard**:
the default already holds at mount, so the call confirms a state rather than
establishing one, and reports may be requested immediately as they are for the
keyboard today. `tuh_hid_set_protocol_complete_cb` exists if a later release
ever needs to wait on it; this one does not.

---

## 5. Two observations about the tree, recorded rather than acted on

- **`tusb_config.h` carries hand-written Italian comments** (*"Aggiungi queste
  righe per definire la modalità della porta USB (Host)"*). The file has been
  edited directly, outside the release flow. Not a defect and not this
  release's business — but R0473 must not silently overwrite those edits, and
  a diff that removes them would be a change nobody asked for.
- **`main.c` calls itself a SKELETON in its own header**, and R0424 proved how
  expensive that framing was: the report-diff logic lived in its comments, so
  the device enumerated, sent STATUS, and could never send a keystroke —
  found only when Francesco tried to validate it on hardware. **R0473 must not
  repeat the shape**: every piece of logic it adds goes in a host-testable
  module, and what stays in `main.c` is the call.

---

## 6. What Gate 1 owes

The boot-mouse report layout cited to USB HID 1.11 Appendix B.2; the mount
branch and its own tracker; the conversion arithmetic with its worked numbers;
the report floor and the `DEV_STATUS` repeat; the protocol question of §4
answered explicitly; and acceptance criteria on instruments that exist — which
here means `test_rp2040_firmware`, whose harness at `:24` already runs state
machine → packetizer → byte stream → **the Pi's own decoder**, and is therefore
able to prove a pointing packet round-trips before any hardware is involved.
**It already carries R0471's fourth argument** —
`am_input_bridge_init(&L->br, dec_event, dec_reset, (am_input_on_pointing_fn)0, L)`
— so what R0473 adds is a pointing recorder in `loop_t` and a sink to replace
that `0`.
