# R0473 — The RP2040's pointing firmware: a mouse enumerated, converted, and actually transmitted

**OPENED 2026-09-19** under Manifest §28.3, by the session's own decision.
Owner: the **Platform Input** track.

It is opened because **R0471's Gate 4 cannot run without it**, and that was
established by reading the firmware rather than by inferring it from the
symptom. This release is the transmitter.

## The finding

**The RP2040 cannot send a pointing packet at all.**
`firmware/rp2040/src/main.c:80-82` returns early for every HID instance whose
protocol is not `HID_ITF_PROTOCOL_KEYBOARD` — before `tuh_hid_receive_report`,
so a mouse is never even asked for a report — and `am_hid_report.c` is a boot
**keyboard** converter by contract.

**Why that matters more than it looks.** A mouse plugged into the Pico produces
**legitimate silence**. An instruction to plug one in and watch would have had a
false negative built into it, which is the failure that cost three board
sittings on R0470 and which the bench-instruction rule exists to prevent. The
gap is named here so no sitting is spent discovering it.

## What this release is, and is not

**It is a new producer, not a new pipeline** — and that is verified, not hoped:

- `am_packetizer.c` is **TYPE-agnostic** (`am_pkt_encode(frame, p->seq,
  out.type, out.arg)`), so the five new types need no change to it;
- `am_kbd_out_t` is `{type, arg}` and already carries any of the nine;
- the SEQ counter is one running counter shared by both families, which is
  exactly what the Pi's family-independent gap rule assumes;
- `include/aminds/am_packet.h` already declares the five types — R0471 added
  them, and both codebases include that header verbatim.

**It is not a rework of the keyboard path.** `am_keymap.c` and `am_kbd_state.c`
are untouched.

## The hazard, named at Gate 0 so Gate 1 cannot walk into it

**`am_hid_mount` must not be reused for the mouse.** Its header says what it is:
*"which HID interfaces are keyboards, and when the DEVICE as a whole appears and
disappears."* Feeding mouse interfaces into that counter would fold a mouse's
presence into the **keyboard's**, and since every STATUS detached makes the Pi
release all held keys, unplugging a mouse would drop every key the user was
holding — the exact defect R0424 was opened to repair after Francesco saw three
STATUS attached for one keyboard on 2026-09-03.

## What it owes

1. A second `tuh_hid_mount_cb` branch for `HID_ITF_PROTOCOL_MOUSE`, with its
   own presence tracking — which, once `am_hid_mount.c` was read, turns out to
   be **a second instance of the existing type**, not a new module and not a
   parameter: that file holds no notion of a keyboard at all, only
   `(dev, instance)` slots and the two presence edges. `am_hid_mount.c` is not
   edited.
2. A boot-mouse report converter, the sibling of `am_hid_report.c`: pure, total
   and **host-testable** — built on a layout Gate 1 must **source**, since no
   USB HID specification exists in this repository and the citation this
   release's first draft carried (*"Appendix B.2"*) pointed at a document
   nobody here can open. What is reachable is TinyUSB's own boot-report
   structure, **read this session**: `hid_mouse_report_t` is
   `{buttons, x, y, wheel, pan}` — **five bytes, not the classic three** — so
   the converter must honour a **short** report, exactly as the keyboard side
   already honours a short one. `wheel` and `pan` are read and discarded: the
   Amiga's controller port has no scroll axis.
3. The CPI → Amiga-count conversion, its residual and its cap (A1.2(15)) —
   arithmetic that has **already been wrong once by a factor of 200**, caught at
   the fifth blind Gate 2, and therefore tested rather than eyeballed.
4. The unconditional 8 ms report floor (A1.2(16)) — which **introduces a
   timebase**, since `main()` is `for (;;) { tuh_task(); }` and the firmware
   reads no clock today. `board_millis()` is the one to use: already available,
   because `tinyusb_board` is already linked.
5. `DEV_STATUS` repeated once per second while attached (A1.2(13)).

## Status

**OPEN. Gate 0 COMPLETE 2026-09-19** (`docs/research_gate0.md`).
**GATE 1 CLOSED 2026-09-19** (`specs/pointing_firmware.md`).
**GATE 3 DONE 2026-09-19.**

**The evidence, measured and predicted.** Host `verify` **rc=0, 29 448
`[PASS]`, 0 `[FAIL]`** — up from 29 448's predecessor 29 430 by **exactly the
18** the new pointing cases print, a figure stated before the run and matched
after it. The firmware oracle passes **all** its cases, pointing and keyboard
alike, through the Pi's own decoder. The freestanding syntax check covers the
new converter. **And the device image builds**: `aminds_kbd.uf2`, rc=0, no
warnings.

**Two defects were caught by instruments rather than by review, which is the
point of having them.** The oracle's first run failed two CPI cases — and the
arithmetic was right: the harness's recorder is bounded at 128 entries and 200
events had overflowed it, so the instrument was too small and not the code. The
fix used the running total the keyboard half had carried all along for exactly
this. Then the device build stopped at `main.c:259`, *"implicit declaration of
function 'board_millis'"* — Gate 1 had chosen that call because
`tinyusb_board` was already linked, and the premise was wrong: its header comes
from a different interface target. The SDK's own
`to_ms_since_boot(get_absolute_time())` needs **no new header and no new link**,
`pico/stdlib.h` being included already. Smaller by the very measure Gate 1 was
using, and found only because the build was attempted.

**What Gate 1 settled, and two of them shrank the release.** Presence is **a
second instance of `am_hid_mount_t`**, not a new module and not a parameter,
because that file holds no notion of a keyboard — so a tested file is not
edited at all. The boot-protocol question is **closed**: the SDK initialises
devices in boot protocol, so the explicit `set_protocol` call remains only to
state the assumption in code (§7.2), with no sequencing hazard. The report
floor and the `DEV_STATUS` repeat **introduce a timebase** into a loop that
reads no clock today; `board_millis()` serves, already linked. And the **default
CPI is declared here as a convention** — `AM_MOUSE_DEFAULT_CPI 1000`, owner
Francesco — because a boot-protocol mouse never states its resolution, so it
cannot be discovered, only chosen.

**Ten of the twelve criteria run on the host**, because the existing loop
harness already carries traffic from the state machine through the packetizer
to **the Pi's own decoder**. The two that do not are the firmware build and the
bench, and both are Francesco's.

**No ADR is expected.** ADR-0034 Amendment A1 already ratified the packet types,
the payload units, the report floor and the repeat; this release implements a
contract that is already law. If Gate 1 finds otherwise it says so and stops.

## The question that was open at Gate 0, and is now answered

Whether TinyUSB delivers mouse reports in BOOT protocol was raised at Gate 0 as
undecidable from this tree, since `tusb_config.h` says nothing about protocol
selection. **It was then decided by reading the SDK**: `hid_host.h:94-95` states
*"Device will be initialized in Boot protocol for simplicity"*. A boot-report
parser is therefore correct as the firmware stands, and the failure feared — a
device-defined layout misread as a boot report, inventing motion — does not
arise by default.

**The explicit `tuh_hid_set_protocol(..., HID_PROTOCOL_BOOT)` call stays**, for
a different reason than the one that motivated it: to state the assumption in
the code rather than rest on a default a future SDK could change (§7.2). There
is **no sequencing hazard** — the default already holds at mount, so the call
confirms rather than establishes, and reports may be requested immediately, as
they are for the keyboard today.

## The honest limits

- **`main.c` is not host-compilable** — it needs TinyUSB and the Pico SDK. R0424
  proved what that costs: its report-diff logic lived in `main.c`'s comments, so
  the device enumerated, sent STATUS, and could never send a keystroke, found
  only when Francesco tried to validate it. **Every piece of logic this release
  adds goes in a host-testable module; what stays in `main.c` is the call.**
- **The image is Francesco's to flash.** `cmake -B build-rp2040 -S
  firmware/rp2040 -DPICO_SDK_PATH=…` produces `aminds_kbd.uf2`, and the device
  is his alone, exactly as the Pi is.
- **`tusb_config.h` carries his own hand-written edits.** They are not to be
  overwritten silently.

## What is Francesco's

1. **Flashing the firmware**, and the sitting that follows.
2. **Acceptance of R0471 through this release** — a guest tracking a real mouse.
   That single outcome accepts both, and nothing this session can do reaches it.

---

## FROZEN — Gate 5, 2026-09-20

**Definition of Done (§32), item by item.**

*Functional (§32.1):* **the RP2040 transmits what the Pi was already listening
for.** A USB mouse is enumerated, its boot report converted, and the ratified
packet types sent — demonstrated on the board in the same sitting that accepted
R0471, since without this release that sitting could not have happened at all.

*Technical (§32.2):* host `verify` **rc=0, 29 476 `[PASS]`, 0 `[FAIL]`**; the
freestanding check covers `am_mouse_report.c` under `-Werror` without libc; the
device image builds **rc=0, `aminds_kbd.uf2` 63 488 bytes, no warnings**. The
release is a new producer only: `am_packetizer.c`, `am_packet.h`, the bridge
and the Pi model were untouched, the packetizer having been built TYPE-agnostic
in R0424.

*Validation (§32.3):* the firmware oracle drives every case **through the Pi's
own decoder** — short reports of 3, 4 and 5 bytes, buttons as edges and before
motion, the CPI residual with no drift over 1 000 reports, the anti-windup cap,
and the release's central hazard: **a mouse unplugged while a key is held
releases nothing**, proved on two independent mount trackers. **Bare-metal
validation performed by Francesco**, accepted.

*Documentation (§32.4):* `specs/pointing_firmware.md`, `docs/research_gate0.md`,
`docs/gate4_result.md`, `host/validation_plan.md`. **No ADR of its own** —
ADR-0034 Amendment A1 had already ratified the types, the payload units, the
report floor and the repeat — so there is no Gate 2 history to move.

**What this freeze records against itself.** Two claims were corrected by tools
rather than by review: the oracle's first run failed two CPI cases and **the
instrument, not the code, was wrong** — the harness recorder truncated at 128
entries while the test produced 200 events; and the device build stopped at an
undeclared `board_millis`, because Gate 1 had chosen it on a premise about
linkage that turned out to be false. The SDK's own clock needed no new header
and no new link.
