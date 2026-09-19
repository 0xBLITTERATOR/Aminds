# R0473 — Gate 1 specification: the RP2040 sends what the Pi is already listening for

**2026-09-19.** Written against `firmware/rp2040/` at commit `95d0ae0f`, and
against the Pico SDK at `/home/francesco/pico/pico-sdk/` — the one the firmware
actually builds with. Every line number below was produced by reading the file
it names. Gate 0's record: `docs/research_gate0.md`.

**Authority.** ADR-0034 Amendment A1 revision 8, RATIFIED 2026-09-19, which
already fixes the packet types, the payload units, the report floor and the
`DEV_STATUS` repeat. **No ADR is expected**; this release implements a contract
that is already law.

---

## 1. What changes, and the shape of the change

**Two files created, two edited, and `am_hid_mount.c` deliberately untouched.**

| file | action | why |
|---|---|---|
| `firmware/rp2040/include/am_mouse_report.h` | **new** | the boot-mouse report → events converter's interface |
| `firmware/rp2040/src/am_mouse_report.c` | **new** | the converter: pure, total, **host-testable** |
| `firmware/rp2040/src/main.c` | edited | the mount branch, the sinks, the timebase |
| `firmware/rp2040/tests/test_rp2040_firmware.c` | edited | pointing cases on the existing loop harness |
| `firmware/rp2040/CMakeLists.txt`, root `CMakeLists.txt` | edited | the new module in both builds |
| `firmware/rp2040/src/am_hid_mount.c` | **NOT edited** | see §2 |

**The rule this release holds itself to, because R0424 broke it and Francesco
paid:** *every piece of logic goes in a host-testable module; what stays in
`main.c` is the call.* R0424 left the report-diff logic in `main.c`'s comments —
the one file the project cannot host-test — so the device enumerated, sent
STATUS, and could never send a keystroke.

---

## 2. Presence: a second instance, not a second module

`am_hid_mount.c` was read in full (89 lines) and **contains no notion of a
keyboard**: slots of `(dev_addr, instance)`, a `count`, and two functions
returning the none-to-one and one-to-none edges. The keyboard-ness is entirely
in the caller.

```c
static am_hid_mount_t g_mount;         /* keyboards, as today */
static am_hid_mount_t g_mouse_mount;   /* R0473: pointing devices */
```

**That is the whole mechanism.** No parameter, no new module, no edit to a
tested file. The hazard Gate 0 named stands and is avoided by construction:
mouse interfaces never enter `g_mount`, so unplugging a mouse cannot emit the
keyboard's STATUS detached and cannot release the user's held keys — the R0424
defect, which is exactly what reusing one tracker would have reintroduced.

---

## 3. The mount branch

`tuh_hid_mount_cb` gains a second arm. The keyboard arm is unchanged, character
for character.

```c
uint8_t proto = tuh_hid_interface_protocol(dev_addr, instance);

if (proto == HID_ITF_PROTOCOL_KEYBOARD) {
    ... unchanged ...
} else if (proto == HID_ITF_PROTOCOL_MOUSE) {
    (void)tuh_hid_set_protocol(dev_addr, instance, HID_PROTOCOL_BOOT);
    if (am_hid_mount_add(&g_mouse_mount, dev_addr, instance)) {
        am_mouse_report_init(&g_mouse);
        ptr_send_dev_status(true);            /* DEV_STATUS attached, once */
    }
    tuh_hid_receive_report(dev_addr, instance);
} else {
    return;                                   /* still refused, still silent */
}
```

**Why the `set_protocol` call is there even though it changes nothing today.**
`hid_host.h:94-95` says the device *"will be initialized in Boot protocol for
simplicity"*, so boot is already the default and a boot parser is already
correct. The call **states the assumption in the code** rather than leaving it
resting on an SDK default a future version could change silently (§7.2). **No
sequencing hazard**: the default holds at mount, so the call confirms a state
rather than establishing one, and the report request follows immediately as it
does for the keyboard. `tuh_hid_set_protocol_complete_cb` is not needed and is
not installed.

**The three constants are verified, not assumed** (`hid.h:68-73`):
`HID_ITF_PROTOCOL_NONE = 0`, `HID_ITF_PROTOCOL_KEYBOARD = 1`,
`HID_ITF_PROTOCOL_MOUSE = 2`. The `else` arm therefore catches **NONE**, and
refusing it is correct rather than merely cautious: `tuh_hid_set_protocol` is
documented as *"only supported by Boot interface
(`tuh_n_hid_interface_protocol() != NONE`)"*, so a NONE interface is precisely
the one this branch must not touch. It stays silent and unparsed, exactly as
today.

`tuh_hid_umount_cb` gains the mirror arm, emitting `DEV_STATUS` detached on the
one-to-none edge.

---

## 4. The converter — `am_mouse_report`

**The layout, sourced from the implementation this firmware compiles against**
(`tinyusb/src/class/hid/hid.h:293-301`, *"Standard HID Boot Protocol Mouse
Report"*): `{uint8_t buttons; int8_t x; int8_t y; int8_t wheel; int8_t pan;}`.

**Five bytes, not the classic three, and the converter must honour a SHORT
report.** A device may send 3, 4 or 5; a parser demanding five would silently
drop every mouse that sends three, which is most cheap mice. This is the
discipline `am_hid_report_feed` already applies on the keyboard side (*"`len`
shorter than 8 is honoured rather than rejected"*), and it is applied here for
the same reason.

**`wheel` and `pan` are read and discarded.** The Amiga's controller port has no
scroll axis. Stated so a later reader does not "fix" their absence.

```c
#define AM_MOUSE_BUTTON_LEFT   0x01u
#define AM_MOUSE_BUTTON_RIGHT  0x02u
#define AM_MOUSE_BUTTON_MIDDLE 0x04u

typedef struct am_mouse_report {
    uint8_t  buttons;      /* the previous button mask, for edge detection */
    int32_t  acc_x;        /* the CPI residual, in Amiga counts x cpi       */
    int32_t  acc_y;
    uint16_t cpi;          /* the device's counts per inch (see 5)          */
    bool     have_previous;
} am_mouse_report_t;

typedef void (*am_mouse_out_fn)(void *ctx, uint8_t type, uint8_t arg);

void am_mouse_report_init(am_mouse_report_t *r);
void am_mouse_report_feed(am_mouse_report_t *r,
                          const uint8_t *report, uint16_t len,
                          am_mouse_out_fn out, void *ctx);
```

**Emission order within one report**, and it matters for the same reason the
keyboard's does: **buttons before motion**. A click is a position plus a state,
and presenting the state first means the Pi's model never sees a button land at
a position the pointer has already left.

`am_mouse_report_feed` emits, through `out`, at most three events per report:
`AM_PKT_PTR_BTN` when the button mask changed, then `AM_PKT_PTR_DX` and
`AM_PKT_PTR_DY` when their converted values are non-zero.

**The buttons map straight through**: HID bit 0 → bit 0 left, bit 1 → bit 1
right, bit 2 → bit 2 middle, and that is the ARG the contract defines. Bits 3-7
are masked off, since the contract reserves them and the Pi ignores them.

---

## 5. The CPI conversion, its residual, and its cap

Verbatim from A1.2(15), which this release implements rather than reinterprets:

```
acc  += delta * 200;                       /* 200 Amiga counts per inch */
out   = clamp(acc / cpi, -127, +127);
acc  -= out * cpi;                         /* the residual */
acc   = clamp(acc, -(4*127*cpi), +(4*127*cpi));   /* the anti-windup cap */
```

**The clamp is applied to the RESIDUAL, after `out` is subtracted** (condition
C-8 of the eighth blind review). Both placements are safe; only one is
testable, and this is it.

**`acc` is `int32_t`, and the width is not magic.** The largest cap is
`4 × 127 × 1600 = 812,800`, which is **2,642× below** `int32_t`'s range.

**This arithmetic has been wrong once already**, by a factor of 200: the fifth
blind Gate 2 found a cap that would have pinned the mouse at **1.59 in/s**
against a design point of **32**. It is therefore tested with worked numbers
(§7, T5–T7), never eyeballed.

**THE DEFAULT CPI IS A DECLARED CONVENTION, and this specification declares it**
— A1.5 carried it into Gate 1 intact, so it is this Gate's to settle:

> **`AM_MOUSE_DEFAULT_CPI 1000`**, as one named constant.

**Why 1000 and why a convention rather than a finding.** The boot mouse report
carries displacements and **no resolution field** — a boot-protocol device never
states its CPI, so it cannot be discovered from the report. 1000 is the common
modern optical default; a 400-CPI device will feel 2.5× fast and a 1600-CPI one
1.6× slow, and **both remain perfectly usable**, because the conversion is a
scale and not a correctness property. **Owner: Francesco.** **Trigger:** a
pointer that feels wrong on his own mouse — one constant changes it — or a
later release that reads the HID report *descriptor* (not the boot report) to
recover the true resolution.

---

## 6. The report floor, the repeat, and the timebase this introduces

**The firmware reads no clock today**: `main()` is `for (;;) { tuh_task(); }`.
Both obligations below need one, so this release adds a timebase, and says so
here rather than letting Gate 3 discover it.

**`to_ms_since_boot(get_absolute_time())`** is the source — **corrected at Gate 3
by the compiler, not by preference.**

This specification first chose `board_millis()` (`tinyusb/hw/bsp/board_api.h:100`)
on the grounds that `tinyusb_board` is already linked, so it would cost no new
dependency, and dismissed the SDK call as one that *"would add `pico_time`"*.
**Building the image disproved both halves.** `board_millis` is declared in
`bsp/board_api.h`, whose include path comes from the `tinyusb_bsp` interface
target, and the build stopped at `main.c:259` with *"implicit declaration of
function 'board_millis'"*. Meanwhile the SDK call needs **no new header and no
new link at all**: `pico/stdlib.h` is already included by `main.c`, and it
includes `pico/time.h` at its own line 12.

So the SDK route is smaller **by exactly the measure this specification was
already using**, and the original reasoning simply had the facts the wrong way
round. Recorded rather than quietly swapped, because the interesting part is
that the claim was checkable and was not checked until the compiler ran.

```c
for (;;) {
    tuh_task();
    ptr_service(board_millis());    /* the floor and the repeat */
}
```

- **The floor (A1.2(16)):** while a pointing device is attached, a sample is
  sent **at least every 8 ms**, moving or still. Its purpose is upstream of
  this firmware: the Pi's gap rule and its button recovery both need samples to
  arrive when nothing is moving.
- **The repeat (A1.2(13)):** `DEV_STATUS` attached is re-sent **once per
  second** while attached, which is what makes a lost attach self-heal within a
  second rather than needing a recovery rule.

**Neither may be sent from inside a USB callback**, and this is a hard rule with
a history: `main.c`'s own header records that the supplied proposal called
`tuh_task()` from within a report callback, re-entering the USB stack. Nothing
here calls a USB routine from a callback; `ptr_service` runs in the loop.

---

## 7. Acceptance criteria — all but two run on the host

The loop harness in `test_rp2040_firmware.c:24-62` already runs
**state machine → packetizer → byte stream → the Pi's own decoder**, and
already carries R0471's fourth argument as `(am_input_on_pointing_fn)0`. R0473
replaces that `0` with a recorder, and everything below is then executable
without hardware.

| # | criterion | instrument |
|---|---|---|
| **C1** | a boot report of 3, 4 and 5 bytes are all honoured; a 5-byte one's `wheel`/`pan` change nothing | `test_rp2040_firmware` |
| **C2** | buttons emit `PTR_BTN` **only on change**, and **before** the motion of the same report | same |
| **C3** | the button mask maps left/right/middle to bits 0/1/2, reserved bits masked | same |
| **C4** | motion round-trips **through the Pi's decoder** as `AM_PTR_EV_DX`/`DY` with the expected counts | same |
| **C5** | at 1000 CPI: slow motion is non-zero, and **no drift over 10,000 reports** | same |
| **C6** | the residual clamp feeds back: the cap at `4 × 127 × cpi`, and a 200 in/s run leaves **no coasting** | same |
| **C7** | at 400 and 1600 CPI the conversion scales as specified — **the factor-of-200 defect cannot recur silently** | same |
| **C8** | a pointing detach emits `DEV_STATUS` with ARG `0x00`, and **does not touch the keyboard's** presence: a mouse unplugged while a key is held releases **nothing** | same, driving both families through one loop |
| **C9** | SEQ is shared and monotonic across interleaved keyboard and pointing traffic, with no gap raised | same |
| **C10** | `verify` green, and its `[PASS]` count risen by exactly the new lines | `cmake --build build --target verify` |
| **C11** | the firmware image builds | `cmake -B build-rp2040 -S firmware/rp2040 -DPICO_SDK_PATH=/home/francesco/pico/pico-sdk` — **DISCHARGED by this session**, rc=0, no warnings, `aminds_kbd.uf2` produced. It was written here as Francesco's because the SDK was assumed absent; it is on this machine, so the build is not his and only the **flashing** is |
| **C12** | a real mouse moves a real pointer | **Francesco's, on the bench** |

**C8 is the criterion that guards the release's main hazard**, and it is
expressible only because both families share one harness.

**What has no host criterion, stated rather than papered over:** the mount
branch itself and `ptr_service`'s timing live in `main.c`, which needs TinyUSB
and the SDK and is compiled by no host target. They are covered by C11 (it
builds) and C12 (it works), and by nothing in between. That is the same honest
limit R0470 recorded, and it is why everything else was pushed out of `main.c`.

---

## 8. Residuals

| id | statement | class | owner / trigger |
|---|---|---|---|
| **C-FW1** | the default CPI is **1000**, declared here; a boot-protocol mouse never states its resolution | convention | Francesco; trigger: a pointer that feels wrong, or a release that reads the HID report descriptor |
| **R-FW1** | the mount branch and the service tick live in `main.c`, which **no host test executes**. **Twice narrowed in one session, each time against evidence.** It first read *“no host test”*; that was sharpened to *“no compiler at all in this repository”* after `tools/check_rpi4_driver_syntax.sh` was found to compile the five pure modules and not this one — **and that was true of the repository and false of this machine.** The Pico SDK is at `/home/francesco/pico/pico-sdk`, so the device build runs here: it **compiles and links**, producing `build-rp2040/aminds_kbd.uf2`. What remains uncovered is therefore **execution, not compilation** — and the compiler earned its keep immediately, stopping the first build at an undeclared `board_millis` | disclosed limit | Platform Input; trigger: any defect found on the bench that running the code could have caught |
| **R-FW2** | `wheel` and `pan` are discarded | scope note | Platform Input; trigger: a guest that wants a scroll axis, which OCS has no port for |
| **R-FW3** | `am_hid_report.h`'s citation to *"USB HID 1.11, Appendix B.1"* points at a document absent from this repository, exactly as this release's own first draft did for B.2 | inherited §6.4 exposure | Platform Input; trigger: a USB HID specification entering the corpus |

---

## 9. What Gate 3 will need

The two new files and the four edits; the pointing recorder in the loop
harness; C1–C10 green with the `[PASS]` arithmetic reconciled; and **then it
stops** — C11 and C12 are Francesco's, and this release hands him a firmware
image plus R0471's validation plan, which together are the first configuration
in which a mouse can move an Amiga pointer.
