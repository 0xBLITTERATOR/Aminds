# R0472 — Gate 1 specification: walking a HID report descriptor for a hat and two buttons

**2026-09-19.** Written against `firmware/rp2040/` at commit `cab19f26` and
against the Pico SDK's TinyUSB at `/home/francesco/pico/pico-sdk/lib/tinyusb/`,
the one this firmware compiles with. Every constant below was read from the file
it names. Gate 0's record: `docs/research_gate0.md`.

**Authority.** ADR-0034 Amendment A1 revision 8, RATIFIED 2026-09-19, which
already fixes `SW_STATE`'s six bits and `DEV_STATUS`'s class bit. **No ADR is
expected**; this release adds no packet type and no wire change.

**Scope.** Firmware only. R0471 already delivered and tested the entire Pi half
— the four directions, both buttons, per-class detach, the empty-port posture
and the bounded held-direction count after a reset.

---

## 1. What changes

| file | action | why |
|---|---|---|
| `firmware/rp2040/include/am_hid_descriptor.h` | **new** | the walk's interface and its field map |
| `firmware/rp2040/src/am_hid_descriptor.c` | **new** | the walk: pure, total, **host-testable** |
| `firmware/rp2040/include/am_pad_report.h` | **new** | field map + report bytes → `SW_STATE` |
| `firmware/rp2040/src/am_pad_report.c` | **new** | the extraction, also pure |
| `firmware/rp2040/src/main.c` | edited | a third mount arm and a third tracker instance |
| `firmware/rp2040/tests/test_rp2040_firmware.c` | edited | pad cases on the existing loop harness |
| `firmware/rp2040/CMakeLists.txt`, root `CMakeLists.txt` | edited | both builds |

**Nothing else.** Not `am_packetizer.c`, not `am_packet.h`, not the bridge, not
the Pi model — all already type-agnostic or class-aware.

**The rule this release holds itself to, twice paid for:** the logic goes in
host-testable modules and `main.c` gets the call. R0424 broke it and the device
could never send a keystroke; R0473 held it and its only surprise was caught by
a compiler.

---

## 2. Why the walk is ours — settled at Gate 0, restated because it justifies the whole release

`tuh_hid_parse_report_descriptor` cannot be used. Three independent reasons,
each read from the SDK:

1. **Its output carries no offsets.** `tuh_hid_report_info_t` is
   `{report_id, usage, usage_page}`, and the two length fields are **commented
   out with a TODO** (`hid_host.h:50-58`).
2. **Its own field accumulation is commented out** — `ri_report_size` and
   `ri_report_count` at `hid_host.c:653-654`, and again in the GLOBAL arm.
3. **It mis-advances.** `desc_report += size` uses the raw 2-bit size field,
   which is not a byte count (see §3). Harmless for the three things TinyUSB
   reads; fatal here.

And the header says it outright at `:87`: *"For complicated report, application
should write its own parser."*

---

## 3. The item encoding, and the one trap in it

A short item is a prefix byte `{size:2, type:2, tag:4}` — TinyUSB's own parser
declares exactly that bitfield and cites *"Report Item 6.2.2.2 USB HID 1.11"*
(`hid_host.c:637-645`).

> **THE SIZE FIELD IS NOT A BYTE COUNT.** It encodes **0, 1, 2 or 4** bytes,
> with the value **3 meaning four**. Sourced from TinyUSB's *builder*:
> `HID_REPORT_ITEM` emits the prefix followed by `HID_REPORT_DATA_##size`, and
> `_3` is `U32_TO_U8S_LE` (`hid.h:594-600`).

**The walk translates it; nothing else in this repository does.** A walk that
copies the SDK's `+= size` desynchronises on the first four-byte item and reads
the rest of the descriptor as garbage — and, worse, would usually *appear* to
work, because most gamepad descriptors contain no four-byte item at all. That is
a defect that waits for one unusual device, which is exactly the kind this
project keeps paying for.

**Provenance, stated plainly:** the USB HID specification is **not in this
repository** (`docs/references/` holds three SD Association PDFs and nothing
else). Every encoding fact above is cited to TinyUSB's source, the
implementation this firmware compiles against — the same disposition R0473 used
for the boot mouse layout. **Owner: Platform Input; trigger: a USB HID
specification entering the corpus.**

---

## 4. The walk

```c
typedef struct am_pad_field {
    uint16_t bit_offset;     /* from the start of the report's data */
    uint8_t  bit_size;
    bool     found;
} am_pad_field_t;

typedef struct am_pad_map {
    bool           ok;               /* a usable device: hat + two buttons */
    uint8_t        report_id;        /* 0 when the descriptor uses none */
    am_pad_field_t hat;
    int32_t        hat_logical_min;  /* the hat's null/range, read not assumed */
    int32_t        hat_logical_max;
    am_pad_field_t button[2];
} am_pad_map_t;

bool am_hid_descriptor_walk(const uint8_t *desc, uint16_t len, am_pad_map_t *out);
```

**State the walk carries**, all of it from the constants read at `hid.h:604-729`:

- **Global:** `usage_page` (`RI_GLOBAL_USAGE_PAGE = 0`), `report_size`
  (`= 7`), `report_count` (`= 9`), `report_id` (`= 8`), `logical_min`/`max`
  (`= 1`/`2`). Global state persists across items until changed — that is what
  makes it global, and a walk that resets it per item would mislocate every
  field after the first.
- **Local:** a small queue of `usage` (`RI_LOCAL_USAGE = 0`) plus
  `usage_min`/`usage_max` (`= 1`/`2`). **Local state is cleared after every
  MAIN item** — the rule that makes usages bind to the fields that follow them.
- **A bit cursor**, advanced by `report_size × report_count` on every
  `RI_MAIN_INPUT` (`= 8`), which is the only way a field's position is known.
- **Collection depth**, via `RI_MAIN_COLLECTION` (`= 10`) and
  `RI_MAIN_COLLECTION_END` (`= 12`).

**What it looks for**, using the usages read at `hid.h:747-795`:

- **The hat:** the first INPUT field whose usage page is
  `HID_USAGE_PAGE_DESKTOP` (`0x01`) and whose usage is
  `HID_USAGE_DESKTOP_HAT_SWITCH` (`0x39`). Its **logical minimum and maximum
  are read, never assumed** — a hat is commonly 0–7 with a null value outside
  the range, but 1–8 exists, and assuming would silently rotate every direction
  by one.
- **The buttons:** the first two INPUT fields on `HID_USAGE_PAGE_BUTTON`
  (`0x09`), in **descriptor order**, which is the declared mapping. A
  `usage_min`/`usage_max` run — how button arrays are normally declared —
  yields them as consecutive one-bit fields.

**If either is missing, `ok` is false.** The walk never guesses.

---

## 5. Extraction, and the hat's geometry

```c
uint8_t am_pad_report_to_sw(const am_pad_map_t *m,
                            const uint8_t *report, uint16_t len);
```

It returns the six `SW_STATE` bits the ratified contract defines: bit0 forward,
bit1 back, bit2 left, bit3 right, bit4 button 1, bit5 button 2; **1 = closed**.

**The hat's eight positions map to the four switches**, and the diagonals close
two at once — which is what an Amiga joystick does, and which CC-35 already
governs on the Pi side:

| hat value (normalised to 0 = up, clockwise) | switches closed |
|---|---|
| 0 | forward |
| 1 | forward + right |
| 2 | right |
| 3 | back + right |
| 4 | back |
| 5 | back + left |
| 6 | left |
| 7 | forward + left |
| anything outside the logical range | **none** — the null position |

**Normalisation is `value − logical_min`**, which is why the minimum is read
rather than assumed.

**A short report is honoured**, as on the keyboard and mouse sides: a field
whose bits fall beyond `len` reads as zero rather than rejecting the report.

---

## 6. The mount arm, and what a refused device does

A third arm, and a third instance of the tracker — one variable, on R0473's
precedent, because `am_hid_mount_t` holds no device class:

```c
} else if (proto == HID_ITF_PROTOCOL_NONE) {
    if (am_hid_descriptor_walk(desc, len, &g_pad_map) && g_pad_map.ok) {
        if (am_hid_mount_add(&g_pad_mount, dev_addr, instance)) {
            pad_dev_status(true);
        }
        tuh_hid_receive_report(dev_addr, instance);
    } else {
        pad_dev_status_unsupported();     /* see below */
    }
    return;
}
```

**`set_protocol` is NOT called here.** It is documented as supported only for a
boot interface, and a pad is not one — the reason R0473's `else` arm refused
NONE, and that refusal was correct.

**The descriptor is the third argument the firmware currently discards** as
`(void)desc`. It stops being discarded.

**A refused device must not be silent** — silence is the R0470 trap, where
nothing happening was read as a fault for three sittings. The signal uses
**`DEV_STATUS` reserved bit 2**, which the ratified amendment reserves
(bits 2-7) and whose rule is that a receiver **ignores** reserved bits. So the
firmware states the refusal on the wire, forward-compatibly, and the Pi ignores
it today by design.

**That is not yet visible to Francesco, and this specification says so rather
than claiming the trap is closed.** Registered as **R-PAD1**: making the refusal
*observable to a person* needs a consumer on the Pi, which is another release's
work and not this one's. What R0472 guarantees is that the information is on the
wire and in a capture, not that a status line prints it.

---

## 7. Acceptance — every criterion but one runs on the host

The walk and the extraction are pure functions over byte arrays, so they are
fully testable. The loop harness already carries both existing families to the
Pi's own decoder.

| # | criterion | instrument |
|---|---|---|
| **D1** | a synthetic descriptor with a hat and two buttons yields the right offsets, sizes and logical range | `test_rp2040_firmware` |
| **D2** | **a four-byte item does not desynchronise the walk** — the SDK's own failure, reproduced as a test that must pass here | same |
| **D3** | a descriptor with **no** hat, or with fewer than two buttons, yields `ok == false` and **no guess** | same |
| **D4** | the hat's eight positions produce the eight switch combinations of §5, diagonals included | same |
| **D5** | a hat whose logical minimum is **1** produces the same directions as one based at 0 — the assumption that would have rotated every direction | same |
| **D6** | a value outside the logical range closes **nothing** (the null position) | same |
| **D7** | a short report reads missing fields as zero rather than being rejected | same |
| **D8** | `SW_STATE` reaches the Pi's model through the real decoder, and the four pins and two buttons land where ADR-0033 D1 says | same, end to end |
| **D9** | a refused device emits `DEV_STATUS` with reserved bit 2, and **the keyboard's presence is untouched** | same |
| **D10** | `verify` green, `[PASS]` count risen by exactly the new lines | `cmake --build build --target verify` |
| **D11** | the firmware image builds | `cmake --build build-rp2040` — **this session's**, as R0473 established |
| **D12** | a real gamepad plays a real game | **Francesco's, on the board** |

**D2 and D5 are the two that would otherwise ship broken and look fine**, which
is why they are named as criteria rather than left to the walk's author.

---

## 8. Residuals

| id | statement | class | owner / trigger |
|---|---|---|---|
| **C-PAD1** | the mapping: hat switch, first two buttons by descriptor order, everything else refused | convention, declared | Francesco; trigger: his word — adding the analogue stick means adding a threshold convention |
| **R-PAD1** | a refused device is announced on the wire (reserved bit 2) but **nothing on the Pi shows it to a person** | disclosed limit | Platform Input; trigger: the first sitting where a pad is refused and the reason is not evident |
| **R-PAD2** | every HID encoding fact is cited to **TinyUSB's source**, the USB HID specification being absent from this repository | §6.4 exposure, dispositioned | Platform Input; trigger: the specification entering the corpus |
| **R-PAD3** | the mount arm is in `main.c`, which **no host test executes** — though it does now compile, the SDK being on this machine | disclosed limit | Platform Input; trigger: a bench defect a host test could have caught |

---

## 9. What Gate 3 will need

The four new files and the four edits; D1–D10 green with the `[PASS]`
arithmetic reconciled; the image built; and **then it stops** — D12 is
Francesco's, and by then all three device families will have reached the same
bench at the same time.

---

## 9. Amendment, 2026-10-03 — C-PAD1 extended to the X/Y axes

**Why.** Sitting 1 (`docs/gate4_sitting1.md`) characterised Francesco's own
joystick, the Speedlink COMPETITION PRO EXTRA USB (`0079:181c`), on the PC:
its descriptor declares a hat and fifteen buttons, but **its stick drives the
X and Y axes and the hat never moves**. Under C-PAD1 as first declared it
would have been accepted and never moved the Amiga.

**Francesco's decision.** Asked to extend C-PAD1 to the X/Y axes — the
reversible change §8 names — with the recommendation to approve, he answered
**"continua"** (2026-10-03). Recorded as approval of that recommendation;
reversible with one word, as before.

**C-PAD1, as extended:** a device is usable when its descriptor yields **a
hat switch or a Generic Desktop X/Y axis pair**, and at least two buttons.
The four Amiga direction switches come from the hat **or** the axes (ORed:
a device with both reports whichever moves); diagonals close two switches.
Buttons unchanged: the first two by descriptor order are fire 1 and fire 2.
Every other device is still refused, observably.

**C-PAD2 (new convention, declared): the threshold.** An axis closes its
switch in the **outer quarter** of its logical travel: at or below
`min + (max − min) / 4`, or at or above `max − (max − min) / 4`. Each
axis's logical range is read from the descriptor, never assumed; a signed
axis is sign-extended by its field width. The quarter is this release's
choice — nothing in the corpus says where an analogue stick becomes a
pushed switch — symmetric, with a dead centre half so a resting analogue
stick closes nothing. For a digital stick such as the Competition Pro,
whose axes report only extremes and centre, it cannot matter. HID's Y grows
downwards, so a low Y is forward.

**Criteria, amended and added:**

| # | criterion | instrument |
|---|---|---|
| **D3** (refined) | a descriptor with **neither a hat nor an X/Y pair**, or fewer than two buttons, yields `ok == false` and no guess | `test_rp2040_firmware` |
| **D13** | the Competition Pro's own 123-byte descriptor yields hat at bit 16, X at 24, Y at 32, ranges 0..255; its reports give the four directions, the diagonals, fire 1 (button 0) and fire 2 (button 1), its buttons 3 and 4 nothing, a short report no axis switch | same |
| **D14** | the quarter threshold at its edges (63 pushed, 64 centre, 191 centre, 192 pushed on 0..255) and on a signed −127..127 pair (0x81 is left after sign extension) | same |

Host result: `test_rp2040_firmware` 90 `[PASS]`, 0 `[FAIL]` (26 new); both
modules compile freestanding for the RP2040 under `-Werror`; the device image
builds (`aminds_kbd.uf2`, 64 000 bytes).

**Residual C-PAD2** — the quarter threshold, a convention with no source.
Owner: Francesco; trigger: a pad whose resting stick closes a switch, or a
title that needs a different travel.

## 10. Amendment, 2026-10-03 (evening) — C-PAD3, the Competition Pro's own driver

**On Francesco's word** (2026-10-03: no self-powered hub on hand; he asked to
evaluate a device quirk for the Speedlink COMPETITION PRO EXTRA USB).

**Why** (`docs/gate4_diag1.md`, the diagnostic sitting's verbatim log): the
device enumerates, accepts SET_IDLE, and drops off the bus right after the
SETUP of GET_DESCRIPTOR (Report); TinyUSB 0.18 then panics on the root port's
no-device state ("Invalid speed", `hcd_rp2040.c`). Neither TinyUSB nor this
release's walk ever parses the descriptor. Two explanations remain open —
power (H1) or the device's own firmware reacting to the request (H2) — and a
self-powered hub, which would separate them, is not available.

**C-PAD3 (new convention, declared): for USB 0079:181c only, the firmware does
not request the HID report descriptor.** A TinyUSB application class driver
(`usbh_app_driver_get_cb`, tried before the built-in drivers,
`pico-sdk lib/tinyusb/src/host/usbh_pvt.h:62-65`; `firmware/rp2040/src/main.c`)
claims the HID interface of that VID:PID alone, opens its interrupt IN
endpoint, reports DEV_STATUS attached, and reads reports. The descriptor it
walks is the device's own, stored in `am_pad_quirk.c` (123 bytes, read from the
Linux kernel on 2026-10-03, byte-identical to the host fixture
`k_competition_pro`). Mapping, threshold and packets are C-PAD1 extended and
C-PAD2, unchanged; only the descriptor's source differs. No SDK file is
modified. Every other device returns false from the driver's `open` and
reaches TinyUSB's HID driver exactly as before.

**What C-PAD3 tests by itself:** if the joystick stays on the bus without the
request, H2 is confirmed and the joystick works; if it drops anyway, H1
(power) is the remaining explanation and no firmware change can help.

**Acceptance on the host:** `tests/host/test_pad_quirk.c` (this release's own
directory) — the VID:PID match and nothing else; the stored descriptor's
length, first and last item; the walk's X/Y and range; four reports in the
device's layout (centre, up, down-left, right with two buttons): **9 PASS,
0 FAIL**. The driver itself is SDK glue, validated on the board only.

**Images:** `build-rp2040/aminds_kbd.uf2` (65 536 B, sha256 `b7de1f53…`) and
the diagnostic `build-rp2040-diag/aminds_kbd.uf2` (101 376 B, sha256
`15f11914…`, logs `[DIAG] C-PAD3: ...` lines on UART1 GP4). Both build without
warnings; `usbh_app_driver_get_cb` is linked from `main.c.o` (it carries the
SDK declaration's weak attribute and is the only definition).

**Board result, 2026-10-03 (diagnostic sitting 2, `docs/gate4_diag2.md`):**
with C-PAD3 the joystick stays on the bus and its reports arrive (9 bytes,
every transfer OK): H2 confirmed, the quirk stays.

**Residual C-PAD3** — a device-specific path, kept only while the device needs
it. Owner: Francesco; trigger: the sitting's result (if H1, the quirk is
withdrawn; if H2, it stays, recorded), or a TinyUSB update that changes the
host's enumeration.
