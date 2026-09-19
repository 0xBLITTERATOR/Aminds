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
   **own** presence tracker.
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
4. The unconditional 8 ms report floor (A1.2(16)).
5. `DEV_STATUS` repeated once per second while attached (A1.2(13)).

## Status

**OPEN. Gate 0 COMPLETE 2026-09-19** (`docs/research_gate0.md`). Gate 1 next.

**No ADR is expected.** ADR-0034 Amendment A1 already ratified the packet types,
the payload units, the report floor and the repeat; this release implements a
contract that is already law. If Gate 1 finds otherwise it says so and stops.

## The open question Gate 1 must answer, not assume

**Whether TinyUSB delivers mouse reports in BOOT protocol is not decidable from
this tree.** `tusb_config.h` configures host mode, four HID interfaces and one
hub tier, and says nothing about protocol selection; that behaviour lives in the
Pico SDK, which is not in this repository. A mouse reporting in *report*
protocol sends a device-defined layout that a boot parser would misread —
inventing motion rather than failing cleanly. Gate 1 resolves it, and the
preferred resolution is to **call `tuh_hid_set_protocol(..., HID_PROTOCOL_BOOT)`
explicitly at mount**, stating the assumption rather than depending on a default
a future SDK could change (§7.2). **That call is confirmed to exist** —
`hid_host.h:106`, with `HID_PROTOCOL_BOOT = 0` at `hid.h:147` — so what is left
for Gate 1 is the sequencing against the completion callback, not whether the
approach is available.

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
