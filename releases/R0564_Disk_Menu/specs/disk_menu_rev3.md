# SPEC - R0564 *The Disk Menu* (Gate 1's technical specification)

**Status:** Gate 1, **revision 3** (2026-11-18): revision 2 with ADR-0086 Amendment A1 applied (A1 RATIFIED by Francesco 2026-11-18, his answers as received: "a: ratifico (Recommended)" to A1-1 and "a: sì, anche aperto (Recommended)" to A1-2; the delta was reviewed blind with A1, `releases/R0564_Disk_Menu/docs/gate2_a1_review.md`, and its conditions are applied in `specs/disk_menu_rev3_delta_rev2.txt`, folded here by `specs/fold_rev3.py`), and Gate 3's findings resolved where revision 2 was silent (section 14). Revision 2 is `specs/disk_menu.md` at `debbe2be`. *(Revision 2's status line, kept: Gate 1, written 2026-11-17, **revision 2** (2026-11-17, after the blind Gate 2 review of revision 1, `releases/R0564_Disk_Menu/docs/gate2_spec_review.txt`: PASS WITH CONDITIONS C-1..C-15, N-1..N-14; every condition but C-14 applied, C-14 is pending his decision; see the revision log at the end). Revision 1 is `specs/disk_menu.md` at `6a23d314`.)*
**Model in force:** Sonnet 5.5 (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 1 (the release document records the Opus escalation for Gates 0, 2 and 3, `releases/R0564_Disk_Menu/R0564_Disk_Menu.md:7`; Gate 1 is not escalated). Effort: not observable from this session. **Revision 3** was folded by Opus 5.5 (`claude-opus-5-5`, the Gate 3 escalation, configured effort high) from the reviewed delta and Gate 3's record: a rule-14 deviation, recorded.
**Refines:** `docs/adr/0086-disk-menu.md`, revision 3, **RATIFIED by Francesco 2026-11-17**, his words as received: *"R0564: ratifico; tutte a»."* - every one of its Questions 1-18 is answered (a). The ADR is the authority (Manifest 11.1: Manifest, release document, approved specs, tests, code); this spec refines it and contradicts nothing in it. Where the ADR says "Gate 1 chooses", section 1 lists the choice and its reason. Where this spec found something the ADR does not carry, section 12 reports it and does not fix it.
**Tree read:** branch `r0564-gate0` at `1f2ce421` (the ratification commit `0d71fc2c` added dated Amends notes to the ADRs and to `docs/adr/packet_contract_rp2040_pi.md`, so line numbers of the ADR and the contract are those after it, and the contract's s2-s6 table text is still the base text: those edits are Gate 3's); `src/`, `firmware/`, `include/`, `reference/`, `tests/` are as `a2b1e900` left them (the ADR's own evidence tree). Every `file:line` below was opened; `specs/verify_citations_gate1.sh` re-greps them and `specs/verify_citations_gate1_out.txt` is its output.
**What this file is not:** code, a run sheet (Gate 3 writes the Italian run sheet), or a change to any existing file.

Answers of the ratification that bind this spec, by the ADR's own numbers: Q1 (a) title, status and help rows are within "the catalogue"; Q2 (a) the gesture is kept; Q3 (a) RESET closes then passes; Q4 (a) 80 x 16 cells; Q5 (a) sorted and printed; Q6 (a) C-DM1 = 256; Q7 (a) `Inserting <name>` before the stop; Q8 (a) Return on the diskette in the drive is `SAME`; Q9 (a) the hash image carries the menu; Q10 (a) option ON in the shipped image, OFF not byte-identical; Q11 (a) Workbench 1.3's palette cited from the RKM, glyphs approved by him at boot 4; Q12 (a) R-0070-SWAP re-homed; Q13 (a) `flip_cal.c` untouched; Q14 (a) the menu stays open on a refusal; Q15 (a) `current` restored for both requesters; Q16 (a) Intuition keyboard-pointer keys cited at Gate 3 before the run sheet; Q17 (a) boots 1 and 3 merged; Q18 (a) `picotool save` before boot 0.

---

## 1. What the ADR left to Gate 1, and the choice

`grep -n "Gate 1" docs/adr/0086-disk-menu.md` finds the places below (ADR lines 30, 90, 93, 343), plus "names are Gate 1's" at 110 and 113 and the Q11 sentence (`:156`, `:420`). Each is resolved here.

| # | ADR place | What Gate 1 chooses | Choice | Reason | Spec section |
|---|---|---|---|---|---|
| G1-1 | Scope, `:30` | The name and place of the new portable menu unit | `src/hal/rpi4/am_disk_menu.c` and `am_disk_menu.h`, type `am_disk_menu_t`, functions `am_disk_menu_*` | beside `am_disk_select` (the ADR's scope list puts the unit with the board files; `am_disk_select` is the same kind: no MMIO, compiled in the image and in a host test); prefix follows `am_disk_select_*`, `am_disk_swap_*` | 5 |
| G1-2 | D1.1, `:90` | The firmware's host sink: passed at the feed call or at the report's init | **At the feed call**, as one new trailing parameter `const am_hid_host_sink_t *host` of `am_hid_report_feed` (NULL = none) | `am_hid_report_init` runs at power-on, at a keyboard's mount and at its unmount (`firmware/rp2040/src/main.c:310`, `:353`, `:497`) and resets the struct to "nothing held" (it sets `mods`, `keys[]` and `have_previous`, `am_hid_report.c:17-29`; it does not zero the whole struct, N-3): a binding kept in `am_hid_report_t` would need `init` to preserve it or three re-binds, and a missed re-bind loses F12 silently. The feed call already passes the keymap, `on_key` and `ctx` every time (`main.c:387`): one call site, stateless, the NULL default leaves every other caller unchanged | 2.1 |
| G1-3 | D1.4, `:93` | Keep `am_input_bridge_init`'s signature with a five-sink constructor, or change the signature | **Change the signature**: `on_host` is a new parameter between `on_pointing` and `ctx`; no second constructor | a four-sink constructor left in the tree is a path an image can build with the sink silently omitted, the R0470 failure mode that `tests/check_pointing_integration.sh` (4) exists to prevent (`:122-125`); check (4)'s pattern is a prefix and still matches (`am_input_bridge_init(&g_bridge,sink_event,sink_reset,sink_pointing,` followed by `sink_host`), so the check needs no edit; 4 callers are amended (section 3.2) | 3 |
| G1-4 | D2.1, D2.4, `:110`, `:113` | Names of the new functions | `am_input_port_release_held`, `am_input_port_key_down`; `sink_host`; `kbd_input_disk_menu()`; the menu unit's host entries `am_disk_menu_filter_key`, `_filter_pointing`, `_reset`, `_host`, `_host_step`; driver entries `am_disk_menu_drv_*` | verb-noun, port prefix for the port's, unit prefix for the unit's | 3, 4, 5 |
| G1-5 | D5.2, Q11 (a), `:156`, `:420` | The four Workbench 1.3 colours "cited from the RKM at Gate 1" | **No source found: not in the repository, and not in the whole ADCD 2.1 RKM Libraries guide (all 1,559 nodes searched).** The role-to-index table and the code are specified; the four 12-bit values are left as the one unfilled constant `AM_FB_PANEL_RGB12`, to be filled from an RKM citation before Gate 3 starts | see section 8 | 8 |
| G1-6 | D3.3, D7.2 | The language of the panel's strings | **English, ASCII**, the strings exactly as the ADR spells them (`Inserting <name>`, `eject refused: <prev> stays in`, ...); the run sheet is Italian, the panel is not | the ADR gives every string in English; the font covers `0x20..0x7E` only (D5.1); the Amiga's own system text is English | 6 |
| G1-7 | D5.3 | The drawing file's format, the generator, the generated table's shape | `src/hal/rpi4/am_menu_font.txt`; `tools/gen_menu_font.py`; `src/hal/rpi4/am_menu_font.c` and `.h` | section 7 | 7 |
| G1-8 | D6.4 | What `n` is in `[R0564] catalogue n: <name>` | the 1-based entry number, `[R0564] catalogue <i>: <name>`, i = 1..N in sorted order | the panel's position `n/N` is 1-based; one numbering for the capture and the screen | 6.3 |
| G1-9 | D8.1 | The option's default predicate and banner token | default ON iff `AMINDS_KICKSTART_ROM` and not `AMINDS_FLIP_CAL`; banner token ` disk-menu=on`, after ` core0-probe=on`, before the `disk=` token | D8.3 (the hash image carries it), D8.4 (the calibration image has none), boot 4's P image is the shipped image plus the probe, so it needs the menu | 9 |
| G1-10 | D3, D4, D7 | The constants the ADR gives as numbers: page, cells, bound of the wait | spelled once each (sections 5.1, 6.1, 4.1): `AM_DM_PAGE 10u`, `AM_DM_TAKE_BOUND_FIELDS 6u`, `AM_FB_PANEL_*` | A3.D10's rule: constants spelled once | 4-6 |
| G1-11 | Acceptance, T-ID | The operational form of T-ID | the ADR already gives it (`:343-348`); this spec adds the file placement and the invocation (section 10) and one refinement of the per-line test's encoding (section 6.2) so that "one compare, one branch, one call" is literal | | 6, 10 (revision 3: A1.7's identity form, not the loop comparison) |
| G1-12 | D1.1 | Name of the firmware's host table | `firmware/rp2040/include/am_hostmap.h`, `src/am_hostmap.c`, `am_hostmap_build()` | beside `am_keymap.c`, which has `am_keymap_build()` (`main.c:496`) | 2.1 |
| G1-13 | A1.1, A1.3, A1.4, A1.6 | The names and the wiring of the switch | functions `fb_on_line_panel`, `fb_on_line_panel_c0p` (probe images only); `am_fb_rpi4_panel_attach(fb, p, sink)`; **four** `[wiring]` members `panel_sink`, `panel_line_closed`, `panel_line_open`, `panel_base` (6.2) | the driver keeps every function pointer it switches; `main.c` passes the sink's address once | 6.2, 6.4 |

---

## 2. The RP2040 firmware

Placement: `firmware/rp2040/`. Owner group: not applicable (the firmware has no ADR-0068 groups; the host-testable modules are single-threaded, the callbacks run from `tuh_hid_report_received_cb`).

### 2.1 Files, types, signatures

New `include/am_hostmap.h`, `src/am_hostmap.c` (freestanding, no SDK; host-tested):

```c
#include <stdint.h>
#include "aminds/am_packet.h"            /* AM_PKT_HOST_MENU (only am_hostmap.c and the targets that link it need the shared include path) */
#define HID_USAGE_F12  0x45u             /* HID Usage Tables, Keyboard F12; hid.h:435 of the SDK the firmware builds with */
void am_hostmap_build(uint8_t map[256]); /* every entry AM_HOST_NONE, then map[HID_USAGE_F12] = AM_PKT_HOST_MENU */
```

`HID_USAGE_F12` is the value the keymap's own test already treats as the unmapped F12 (`firmware/rp2040/tests/test_am_keymap.c:175`, `map[0x45] == AM_KEY_NONE`) and the SDK names `HID_KEY_F12 0x45` (`/home/francesco/pico/pico-sdk/lib/tinyusb/src/class/hid/hid.h:435`). `am_keymap.c` is **not edited**.

Changed `include/am_hid_report.h` and `src/am_hid_report.c`:

```c
/* in am_hid_report.h (NOT am_hostmap.h, C-7: test_am_hid_report's include path is firmware/rp2040/include only, CMakeLists.txt:3030-3035): */
#define AM_HOST_NONE   0x00u             /* "no host function" (never sent; ADR-0086 D1.2 keeps 0x00 unassigned) */
typedef void (*am_hid_host_fn)(void *ctx, uint8_t host_fn, bool down);
typedef struct am_hid_host_sink {
    const uint8_t *map;      /* 256 entries: usage -> host function, AM_HOST_NONE = none */
    am_hid_host_fn on_host;
    void          *ctx;
} am_hid_host_sink_t;
void am_hid_report_feed(am_hid_report_t *r, const uint8_t *report, uint16_t len,
                        const uint8_t keymap[256], am_hid_key_fn on_key, void *ctx,
                        const am_hid_host_sink_t *host);          /* host may be NULL */
```

`emit_usage` (`am_hid_report.c:53-66`) gains the `host` parameter. The only change is at the `AM_KEY_NONE` return (`:62-64`): before returning, `if (host != NULL && host->map != NULL && host->on_host != NULL) { uint8_t fn = host->map[usage]; if (fn != AM_HOST_NONE) host->on_host(host->ctx, fn, down); }`. `usage_is_key` still filters the status usages first (`:58-60`), so a rollover value never reaches the table. The release loop (`:148-155`) and the press loop (`:163-169`) both call `emit_usage`: the hook therefore inherits release-before-press, the rollover rule (`:140-146`) and the first-report-after-`am_hid_report_init` rule (`!r->have_previous`, `:165`: a press for every usage of that report, so a keyboard plugged in with F12 held sends one MENU; ADR D1.3).

Changed `include/am_kbd_state.h`, `src/am_kbd_state.c`:

```c
/* A host-function edge from the USB layer (ADR-0086 D1.1). Emits AM_PKT_HOST with ARG = host_fn on a PRESS only;
 * a release emits nothing (the Pi toggles; bit 7 of ARG is reserved for a later release edge). */
void am_kbd_mcu_host(am_kbd_mcu_t *s, uint8_t host_fn, bool down);
```

Body: `if (!down) return; emit(s, AM_PKT_HOST, host_fn);` through the file's own `emit` (`am_kbd_state.c:6-14`). `am_kbd_out_t.type` comment (`am_kbd_state.h` "AM_PKT_MAKE / BREAK / RESET / STATUS") gains HOST. `am_packetizer.c` is not touched (it frames `type` and `arg` whatever they are).

Changed `src/main.c` (the one wiring; this file is not host-tested, `main.c:2-5`):

```c
static uint8_t g_hostmap[256];
static void hid_host_edge(void *ctx, uint8_t fn, bool down) { (void)ctx; am_kbd_mcu_host(&g_mcu, fn, down); }
static const am_hid_host_sink_t g_host_sink = { g_hostmap, hid_host_edge, NULL };
/* init: beside am_keymap_build (main.c:496): */   am_hostmap_build(g_hostmap);
/* feed (main.c:387): */   am_hid_report_feed(&g_hid, report, len, g_keymap, hid_key_edge, NULL, &g_host_sink);
```

Callers of `am_hid_report_feed` that get one trailing `NULL` (an API change, the one kind of edit an older test file may take): `firmware/rp2040/tests/test_am_hid_report.c:47`, `:229`, `:237`, `:238`, `:239`; `firmware/rp2040/tests/test_rp2040_firmware.c:193`.

`firmware/rp2040/CMakeLists.txt` gains `src/am_hostmap.c` in the `add_executable` list (beside `src/am_keymap.c`). The root `CMakeLists.txt` targets `test_rp2040_firmware` (`:2979`) and the new T-FW target add `firmware/rp2040/src/am_hostmap.c`. **`am_hid_report.c` does not include `am_hostmap.h`** (it needs only `AM_HOST_NONE`, which is in `am_hid_report.h`), so `test_am_hid_report` (`CMakeLists.txt:3030-3035`, include path `firmware/rp2040/include` only, no `am_hostmap.c`) keeps building with no change but its `NULL` argument edits.

The firmware has no option (ADR D8.2).

---

## 3. The packet contract and the Pi's parser

### 3.1 `include/aminds/am_packet.h` and `docs/adr/packet_contract_rp2040_pi.md`

`am_packet.h`: three edits, in A1's three places (ADR Amends row 4).

1. The enum (`am_packet.h:31-34`): `AM_PKT_DEV_STATUS = 0x09,` followed by a new line `AM_PKT_HOST = 0x0A };` with the comment `/* R0564 (ADR-0086 D1): a host function key; never a key of the guest */`.
2. The bound (`:68`): `f[2] <= AM_PKT_DEV_STATUS` becomes `f[2] <= AM_PKT_HOST`.
3. After the `AM_PKT_DEV_*` constants (`:48-49`):

```c
/* HOST arg values (R0564, ADR-0086 D1.2). The ARG of a HOST packet is a project-defined host function code: never a HID
 * usage, never an Amiga raw code. Every value but the one below is RESERVED: ignored on receipt and counted. 0x00..0x0F are
 * never assigned (ADR-0086 Context 6: on an image that does not know type 0x0A each of them makes the old bridge deliver a
 * phantom event); 0x11..0x7F are for later functions; bit 7 is reserved for a later release edge. */
#define AM_PKT_HOST_MENU  0x10u   /* F12: the disk menu */
```

`reference/include/aminds/am_packet.h` is not touched.

`docs/adr/packet_contract_rp2040_pi.md` (the document tracks the header; ADR D1.7). Exact new text, in the document's own style:

- **s2, TYPE row** (`:36`): append `**R0564 adds** `0x0A`=HOST.`
- **s2, ARG row** (`:37`): append `**HOST → host function code**: `0x10` = MENU (the F12 key). Every other value is RESERVED and ignored on receipt (counted); `0x00..0x0F` are never assigned, `0x11..0x7F` are for later functions, bit 7 is reserved. ARG is never a HID usage.`
- **s3** (after the `DEV_STATUS(a)` bullet, `:59-62`): `- **HOST(fn)** → the Pi's host-function sink (the disk menu), never an Ordered Input Event of the guest. It touches no held key, no keyboard presence and no recovery state. The SEQ-gap rule before it is unchanged (a gap before a HOST packet still releases the keys).`
- **s4** (a new bullet after the SEQ-gap bullet, `:82-86`): `- **A type above the receiving image's bound** → fails validation: a bad frame, the resync of the first row, and the SEQ it consumed shows as a gap at the next good packet, i.e. a release-all. So a new type's ARG, and any later HOST code, must satisfy (ADR-0086 D1.2): on an image whose valid types are `0x01..V`, a frame of type T and ARG A needs A not in `0x01..V`, ((T xor A) + 1) mod 256 not in `0x01..V`, and T ≠ `0xA1`, and the old-bridge probe is re-run for it. A reserved HOST code is ignored and counted.`
- **s5** (`:91-98`, add): `- **A host key** (F12) never reaches the guest: it travels as HOST, not as MAKE or BREAK.`
- **s6** (the codec, `:109-127`): the enum gains `AM_PKT_HOST=0x0A` (comment `// R0564`), the codec copy gains `#define AM_PKT_HOST_MENU 0x10u` (as the applied annotation says, `docs/adr/packet_contract_rp2040_pi.md:133`; C-15), and `am_pkt_valid`'s last line reads `f[2]<=AM_PKT_HOST;   // R0564`.

The frozen releases' `specs/` copies of the codec stay byte-identical (`:134-141`).

### 3.2 `am_input_bridge` (fourth sink, two counters)

Placement `src/hal/am_input_bridge.c`, `include/aminds/am_input_bridge.h`. Common HAL, platform-neutral. Groups: the bridge is wholly the **host** group (ADR-0068 A1: the decode is the host-facing half); no new owner tag.

```c
typedef void (*am_input_on_host_fn)(void *ctx, uint8_t fn);          /* R0564 */
/* in struct am_input_bridge, after on_pointing: */  am_input_on_host_fn on_host;   /* R0564; may be NULL */
/* after `packets` (am_input_bridge.h:78): */
uint32_t host;            /* HOST packets accepted (a known function code) */
uint32_t host_reserved;   /* HOST packets with a reserved function code: ignored */
void am_input_bridge_init(am_input_bridge_t *b, am_input_on_event_fn on_event, am_input_on_reset_fn on_reset,
                          am_input_on_pointing_fn on_pointing, am_input_on_host_fn on_host, void *ctx);
```

`process` (`am_input_bridge.c`, the `switch (type)` after `case AM_PKT_DEV_STATUS:` at `:145`) gains:

```c
case AM_PKT_HOST:
    if (arg == AM_PKT_HOST_MENU) { b->host++; if (b->on_host != NULL) b->on_host(b->ctx, arg); }
    else                         { b->host_reserved++; }
    break;      /* touches neither held[], nor present, nor release_all */
```

`on_host` NULL drops the event as `on_pointing` NULL does (`am_input_bridge.c:37-45`). The gap rule at the top of `process` (`:90-100`) is unchanged: it is family-independent.

Callers of `am_input_bridge_init`, each amended to pass the new fifth argument: `src/hal/rpi4/kbd_input.c:102` (`sink_host`); `src/hal/rpi4/main.c:4621` (the R0422 smoke stage: `(am_input_on_host_fn)0`); `tests/machine/test_input_bridge.c:40, :57, :68, :81, :92, :108, :127, :140, :154` (nine calls: `(am_input_on_host_fn)0`); `firmware/rp2040/tests/test_rp2040_firmware.c:80` (`(am_input_on_host_fn)0`). `reference/include/aminds/am_input_bridge.h` is not touched.

Status line (`src/hal/rpi4/main.c`, the keyboard group at `:2482-2492`): after ` kbd_seq_gaps=` add ` kbd_host=<n>` and ` kbd_host_reserved=<n>` (prefix `kbd_` to match the group and to avoid a bare `host=` token; `tests/check_input_integration.sh:168` pins the four existing names only and is not affected). Not under the option (D8.2).

### 3.3 `am_input_port`: two host-group functions

Placement `src/hal/am_input_port.c`, `include/aminds/am_input_port.h`. Both are **[host]** group functions: they read and write only `[host]` members (`q`, `head`, `tail`, `count`, `refused`, `recovering`, `down`, `refused_make`, `reset_pending`, `dev_pending`, `am_input_port.h:107-114`) and call no model, callback or machine-group function (ADR-0068 A1.D3's host-group rule).

```c
/* R0564 (ADR-0086 D2.4). Pushes a KEY BREAK, in ascending code order, for every code whose bit is set in `down`
 * except `keep` (0xFF = none), through the existing push path (am_input_port_push_key), so a refused BREAK leaves the
 * bit for the recovery exactly as today. out_codes (16 bytes, 128 bits, may be NULL) is cleared and then holds EVERY
 * code for which a BREAK was attempted, a refused one included. Returns the number of codes attempted. NULL port: 0. */
unsigned am_input_port_release_held(am_input_port_t *port, uint8_t keep, uint8_t out_codes[16]);
/* R0564. One bit of `down`: 1 if the guest holds `code` (MAKE accepted, BREAK not). code is masked to 7 bits.
 * NULL port: 0. */
bool     am_input_port_key_down(const am_input_port_t *port, uint8_t code);
```

The port's public interface becomes seven functions (ADR Amends row 10). `tests/check_component_observation.sh`: R4b's group table for the port (`%GROUP_PORT`, the table that holds `am_input_port_push_key => 'host'`, `:654-660`) gains both names as `'host'`.

### 3.4 `kbd_input.c`: the sinks, `sink_host`, the poll step

Placement `src/hal/rpi4/kbd_input.c`. Core 0 (decode runs anywhere on core 0, ADR Context 9). Groups (ADR-0068 A1.D3 tags): the **host** functions are `sink_event`, `sink_reset`, `sink_pointing`, `sink_host` (new) and `kbd_input_poll`; the **machine** functions stay `observe_key` and `record_sink`; wiring functions stay by name. New wiring accessor `kbd_input_disk_menu()`.

The file's non-const file-scope objects after the release: `g_bridge`, `g_port`, `g_disk_select`, **`g_disk_menu`** (the check's R3 list, `check_component_observation.sh:923`, gains it).

```c
static am_disk_menu_t g_disk_menu;                       /* [owner tags are the unit's own, section 5] */
static void sink_event(void *ctx, am_kbd_event_t ev)
{ (void)ctx; if (am_disk_menu_filter_key(&g_disk_menu, &g_port, ev)) (void)am_input_port_push_key(&g_port, ev); }
static void sink_reset(void *ctx)
{ (void)ctx; (void)am_disk_menu_reset(&g_disk_menu, &g_port); (void)am_input_port_push_reset(&g_port); }   /* close first (D2.7), then the RESET */
static void sink_pointing(void *ctx, am_pointing_event_t ev)
{ (void)ctx; if (am_disk_menu_filter_pointing(&g_disk_menu, &g_port, ev)) (void)am_input_port_push_pointing(&g_port, ev); }
static void sink_host(void *ctx, uint8_t fn)
{ (void)ctx; am_disk_menu_host(&g_disk_menu, &g_port, fn); }
void kbd_input_poll(void) { /* the existing drain loop (kbd_input.c:173-176), then: */ am_disk_menu_host_step(&g_disk_menu, &g_port); }
am_disk_menu_t *kbd_input_disk_menu(void) { return &g_disk_menu; }
```

`kbd_input_init` (`:98-104`): `am_input_bridge_init(&g_bridge, sink_event, sink_reset, sink_pointing, sink_host, (void *)0);` and `am_disk_menu_init(&g_disk_menu);`. **One definition per sink** (C-13): the filter call sits inside `#ifdef AMINDS_DISK_MENU` in the body, so with the option OFF (D8.2) the three sinks are today's bodies (`sink_event`: the push only; `sink_reset`: the push only; `sink_pointing`: the push only) and `sink_host` is `(void)ctx; (void)fn;` (the bridge's `host` counter still counts), with no `#else` duplicate; the menu object and its calls are compiled out. Example: `static void sink_event(void *ctx, am_kbd_event_t ev) { (void)ctx;\n#ifdef AMINDS_DISK_MENU\n if (!am_disk_menu_filter_key(&g_disk_menu, &g_port, ev)) return;\n#endif\n (void)am_input_port_push_key(&g_port, ev); }`. `tests/check_input_boundary.sh` (2) reads the first matching function body (`fbody`, `:82`, `:121`) and `check_component_observation.sh` R4b reads raw text, so **check (2)'s amended expectation is the raw-text call set of each body**: `sink_event` calls exactly `{am_disk_menu_filter_key, am_input_port_push_key}`, `sink_reset` `{am_disk_menu_reset, am_input_port_push_reset}`, `sink_pointing` `{am_disk_menu_filter_pointing, am_input_port_push_pointing}`, each push on `&g_port`; `sink_host` `{am_disk_menu_host}` and no push.

`tests/check_input_boundary.sh` check (2) (`:117-129`, the `for pair in` list at `:119`) is amended **where it lives**: `sink_event` calls exactly `am_disk_menu_filter_key` and `am_input_port_push_key(&g_port`; `sink_reset` calls exactly `am_disk_menu_reset` and `am_input_port_push_reset(&g_port`; `sink_pointing` calls exactly `am_disk_menu_filter_pointing` and `am_input_port_push_pointing(&g_port`; `sink_host` calls exactly `am_disk_menu_host` and no push. The check's call-list comparison (`calls != "${want} "`) becomes a comparison against the two-name list per sink.

`%GROUP_DRV` (`check_component_observation.sh:661-666`) gains `sink_host => 'host'` and `kbd_input_disk_menu => 'wiring'`. R4d (no host or machine function names a member of `g_port`) holds: the filter reads `down` only through `am_input_port_key_down` and `am_input_port_release_held`.

---

## 4. The menu's hand-off words and the driver

### 4.1 Constants (spelled once, in `am_disk_menu.h`)

| name | value | reason |
|---|---|---|
| `AM_DM_COLS` / `AM_DM_ROWS` | 80u / 16u | 640 / 8 and 256 / 16: Q4 (a), D4.4 |
| `AM_DM_PAGE` | 10u | `16 - (title + drive + 2 rules + status + help)` = 10 (D3.3) |
| `AM_DM_NAME_COL` | 2u | the list row's first name cell; cells 0-1 are the cursor margin (D6.5) |
| `AM_DM_TAKE_BOUND_FIELDS` | 6u | ADR-0084's longest legitimate gap in core 2's consumption, 4 fields (`docs/adr/0084-flip-core.md:263`), plus one presentation unit, at most 2 fields under LACE (D7.3) |
| key codes | `AM_DM_KEY_UP 0x4Cu`, `_DOWN 0x4Du`, `_RIGHT 0x4Eu`, `_LEFT 0x4Fu`, `_RETURN 0x44u`, `_ESC 0x45u`, `_CAPS 0x62u` | the post-keymap codes of D3.2: `firmware/rp2040/src/am_keymap.c` (Return `0x44`, Esc `0x45`, Right `0x4E`, Left `0x4F`, Down `0x4D`, Up `0x4C`), `am_keymap.h` (`AM_KEY_CAPSLOCK 0x62u`) |

### 4.2 The words and their single writer (ADR D3.4)

The unit's struct `am_disk_menu_t` carries an owner tag on every member, as `am_input_port_t` and `am_disk_swap_t` do. Hand-off words are `volatile uint32_t`, packed `(seq << 16) | payload` and written in **one store**; `seq` is 16 bits and is compared by inequality only (a wrap needs 65,536 unconsumed requests, impossible: the state machine allows one).

| member | tag (writer) | meaning |
|---|---|---|
| `state` (`AM_DM_CLOSED 0`, `_OPEN 1`, `_INSERTING 2`) | `[host]` | |
| `awaiting_view` | `[host]` | set at open; cleared when a view with a different `view_seq` than `view_seq_at_open` has been read |
| `view_seq_at_open` | `[host]` | the view's `view_seq` as read at the open |
| `cursor` | `[host]` | 0-based index; paging derives from it (`cursor / AM_DM_PAGE`) |
| `status` (`AM_DM_ST_NONE`, `_NOCAT`, `_INSERTING`, then one value per refusal outcome of D7.2) | `[host]` | what the status row says; set by the host group only (section 5.3) |
| `owned[16]` | `[host]` | 128-bit set of codes whose later BREAK the guest must not get |
| `caps_pending` | `[host]` | none, MAKE or BREAK |
| `btn_wire`, `sw_wire` | `[host]` | the last BTN and SW words seen on the wire |
| counters `opens`, `withheld`, `released`, `dropped`, `orphan` | `[host]` | D2.10 |
| `req` (`seq`, `index + 1`) | `[host]` | **the request word** |
| `seen` | `[host]` | the `seq` of the last outcome the host group consumed |
| `taken` | `[driver]` | the `seq` of the last request `ks_field` consumed |
| `out` (`seq`, `outcome`) | `[driver]` | **the outcome word**: `seq` is the request's it answers |
| view: `count`, `place`, `current`, `drive`, `busy`, `view_seq` | `[driver]` | **the view** (4.3) |

A request is pending while `(req >> 16) != taken`; an outcome is new while `(out >> 16) != seen`. No word has two writing groups. `am_disk_menu_init` is wiring (the one `memset` at wiring is exempt by name, as `am_input_port_init`'s is).

### 4.3 The view, the outcomes, the drive word

```c
typedef enum { AM_DM_DRIVE_EMPTY = 0, AM_DM_DRIVE_CATALOGUED = 1, AM_DM_DRIVE_FOREIGN = 2 } am_dm_drive_t;   /* EMPTY is 0: wiring leaves it EMPTY (D7.6) */
typedef enum { AM_DM_OUT_NONE = 0, AM_DM_OUT_ARMED, AM_DM_OUT_SAME, AM_DM_OUT_REFUSED_PENDING, AM_DM_OUT_REFUSED_EJECT,
               AM_DM_OUT_REFUSED_KEPT, AM_DM_OUT_EMPTY_LOAD, AM_DM_OUT_EMPTY_ARM, AM_DM_OUT_REFUSED_HASH } am_dm_outcome_t;
typedef struct { uint16_t count; uint16_t place; uint16_t current; uint8_t drive; uint8_t busy; } am_dm_view_t;
```

`current` in the view is the catalogue's `current` index (the entry in the drive, or the incoming one during ADR-0071's interval; with `FOREIGN` it names nothing in the drive); `place` is where the cursor goes at the first view (`current` when `drive` is `CATALOGUED`, else 0: D3.2); `busy` is `am_disk_swap_busy`. Both enums live in `src/hal/rpi4/am_disk_outcome.h` (4.5), which `am_disk_menu.h` includes, because the driver, the OFF image and R0529's harnesses name them without the menu unit; `ks_disk_swap` returns `am_dm_outcome_t`. `AM_DM_OUT_SAME` and `AM_DM_OUT_REFUSED_HASH` are never returned by `ks_disk_swap` (they are `ks_field`'s, D7.1); `AM_DM_OUT_NONE` is returned by no function.

### 4.4 Driver-group functions (called from `ks_field`, bus thread, core 0)

```c
typedef struct { uint8_t state; uint8_t status; uint8_t awaiting; uint16_t cursor; uint16_t req_seq; uint16_t req_index_plus1; uint8_t pending; } am_dm_hostview_t;   /* awaiting: no view written after the open has been read yet */
/* The ONE cross-group read (D3.4): a [driver] function that reads the [host] members req, state, cursor, status.
 * If take != 0 and a request is pending, it also sets `taken` to the request's seq in the same call (no call in between:
 * the decode runs only inside a call, ADR Context 9). */
void am_disk_menu_drv_poll(am_disk_menu_t *m, am_dm_hostview_t *out, int take);
void am_disk_menu_drv_view(am_disk_menu_t *m, const am_dm_view_t *v);      /* writes the view, then view_seq++ (last) */
void am_disk_menu_drv_outcome(am_disk_menu_t *m, uint16_t req_seq, am_dm_outcome_t o);   /* one store */
/* [driver] read of its own outcome word: the outcome that answers request `req_seq`, or AM_DM_OUT_NONE if the outcome word's seq differs (C-1). */
am_dm_outcome_t am_disk_menu_drv_answered(const am_disk_menu_t *m, uint16_t req_seq);
```

`taken` is written only by `drv_poll(take=1)`; `out` only by `drv_outcome`; the view only by `drv_view`.

### 4.5 `main.c`: the driver step, its words, the render (revision 2: C-2, C-3, C-4, C-5, C-8, C-1, N-8)

**The partition between "unconditional" and "under `AMINDS_DISK_MENU`"** (ADR D8.2; revision 1 contradicted itself, C-2). **Unconditional, in every image, the hash image included:** `src/hal/rpi4/am_disk_outcome.h` (new; the two enums, below); `static uint8_t g_df0_drive` and its writers at the boot and in `ks_swap_boundary`; the outcome return of `ks_disk_swap`; the gesture's `prev`; and **one named static, `ks_dm_apply(uint32_t prev, am_dm_outcome_t o)`**, which holds D7.6's rule. **Under the option only:** `ks_menu_step`, its words (`g_dm_first_field`, `g_dm_fields`, `g_dm_take_late`), the panel, the render and the menu's prints. The name `ks_dm_apply` contains no `ks_disk_swap(`, so `tests/check_board_hash.sh` (7), which requires the hash branch of `ks_field` to contain none (`:252-254`), is satisfied.

`src/hal/rpi4/am_disk_outcome.h` (new, header-only, includes `<stdint.h>` only) holds `am_dm_drive_t` and `am_dm_outcome_t` (4.3's two enums, moved here), so that the OFF image, `ks_disk_swap`'s extracted text and R0529's harnesses can name them without the menu unit. `am_disk_menu.h` includes it.

| object | owner | writers (D7.6's places only) |
|---|---|---|
| `static uint8_t g_df0_drive` (an `am_dm_drive_t`; `EMPTY` at wiring) | `[driver]`, the bus thread's boundary-time code (ADR-0071 D11) | `ks_catalogue_boot_drive()` at the boot, after the insert's success test (the boot paragraph below); `ks_dm_apply` (`EMPTY` on `EMPTY_LOAD` and `EMPTY_ARM`, `CATALOGUED` on `ARMED`, others unchanged); `ks_swap_boundary`: `CATALOGUED` on a successful insert (beside `main.c:2903`), `EMPTY` on a refused one (`:2898-2902`) |
| `static uint32_t g_dm_first_field` (0 = no request waiting), `static uint32_t g_dm_fields` (a field count owned by `ks_menu_step`, incremented once per call in every image), `static uint32_t g_dm_take_late` (the counter `dm_take_late`) | `[driver]` | `ks_menu_step` only |

**`prev` and how it is restored** (C-3). `am_disk_select` exposes `init`, `add`, `set_current`, `event`, `take` only (`am_disk_select.h:74-97`); it has no index accessor, but its struct is public. `prev` is the index read as `kbd_input_disk_select()->current` (the access style `main.c` already uses for the unit) **before** `am_disk_select_take` advances it, and `ks_dm_apply` restores it with `am_disk_select_set_current(s, s->name[prev])` (a byte-exact search by name; a FAT directory cannot hold two names that differ only in case, so it finds the entry itself). The catalogue's count is `s->count` and entry `i`'s name is `s->name[i]`; the render's `entry()` callback reads exactly those. No new accessor is added.

`ks_disk_swap` (`main.c:2780`, `static void`, under `#ifndef AMINDS_BOARD_HASH`) becomes `static am_dm_outcome_t ks_disk_swap(am_machine_t *m, const char *name)`: each `return;` becomes `return <outcome>;` by the table below; the end of the function (after `gov_prime();`) returns `AM_DM_OUT_ARMED`; its body, calls and prints are otherwise unchanged (ADR D9).

| `return` site (`main.c`) | outcome |
|---|---|
| `:2797-2798` (busy; after the restore) | `AM_DM_OUT_REFUSED_PENDING` |
| `:2809-2813` (eject refused) | `AM_DM_OUT_REFUSED_EJECT` |
| `:2828-2835` (outstanding sectors, reinserted) | `AM_DM_OUT_REFUSED_KEPT` |
| `:2837-2852` (load failed) | `AM_DM_OUT_EMPTY_LOAD` |
| `:2861-2864` (`am_disk_swap_begin` refused) | `AM_DM_OUT_EMPTY_ARM` |
| end of function | `AM_DM_OUT_ARMED` |

**The gesture's block in `ks_field`** (`main.c:3022-3037`, C-2 (b)): one definition, the existing `#ifdef AMINDS_BOARD_HASH` structure kept:

```c
const char *want = NULL;
uint32_t prev = kbd_input_disk_select()->current;      /* before the take advances it */
if (am_disk_select_take(kbd_input_disk_select(), &want) != 0) {
#ifdef AMINDS_BOARD_HASH
    /* the existing refusal print, unchanged */          ks_dm_apply(prev, AM_DM_OUT_REFUSED_HASH);
#else
    am_dm_outcome_t o = ks_disk_swap(&g_machine, want);   ks_dm_apply(prev, o);
#endif
}
```

`mutate_swap_observation.sh:150` (S20) matches the literal text `ks_disk_swap\(&g_machine, want\);\n#endif` of this block (C-7); its pattern is updated to the two statements above. **`ks_dm_apply`** applies D7.6: `REFUSED_EJECT`, `REFUSED_KEPT`, `REFUSED_HASH` restore `current` to `prev`; `REFUSED_PENDING` keeps D6's restore (inside `ks_disk_swap`); `ARMED`, `EMPTY_LOAD`, `EMPTY_ARM` keep the incoming; and it sets `g_df0_drive` (table above). It runs for both requesters (Q15 a).

**`ks_menu_step(am_machine_t *m)`**, under the option, holds every driver decision, so that T-SWAP extracts it verbatim as R0529's `extract_swap_driver.sh` extracts the others. `ks_field` gains exactly one call, `ks_menu_step(&g_machine);`, **immediately after the gesture's block**, before `am_disk_io_publish` (`:3049`) and `ks_persist`: the gesture first, its order unchanged (ADR D7.1). **In the hash image** `ks_menu_step` is compiled but `g_swap` and every `am_disk_swap_*` call exist only without `AMINDS_BOARD_HASH` (`main.c:1803-1811`, `:2779-2921`), so its hash form is: `busy = 0` and `view.busy = 0`; `SAME` tested first (drive word `CATALOGUED` and requested index equals `current`); every other request is `REFUSED_HASH` at first sight; there is no wait and no bound. **In every image** the 6-field bound counts `g_dm_fields` (incremented once per `ks_menu_step`), never `am_disk_swap_fields` (which is "used for prints only", `am_disk_swap.h:80`, and absent in the hash image).

Steps, in this order, with no call between the poll and the take of one decision:

1. `g_dm_fields++`; `am_disk_menu_drv_poll(m, &hv, 0)`.
2. If `hv.pending`, **first sight** (`g_dm_first_field == 0`: set it to `g_dm_fields`) and decide on **live facts** (the order matters):
   - requested index equals `current`, drive word `CATALOGUED`, and `busy` false (`am_disk_swap_busy`; 0 in the hash image): `SAME`: `drv_poll(take=1)`, `drv_outcome(seq, SAME)`; clear `g_dm_first_field`.
   - hash image: `REFUSED_HASH`: print ADR-0070 D1's line (today's text, `main.c:3025-3031`, naming the requested entry), take, outcome, `ks_dm_apply(prev, REFUSED_HASH)`.
   - `busy` true: take at once; `ks_disk_swap` refuses (`REFUSED_PENDING`) and D6's restore stands.
   - **`hv.state == CLOSED` (C-5 (b))**: the menu was closed by RESET while its request was posted; take at once and call `ks_disk_swap`, as D3.5 says ("`ks_field` takes it after /KBRST"). No `Inserting` frame is waited for (a closed menu latches none), and **`dm_take_late` is not counted**.
   - otherwise: render the `Inserting` row (6.6) and wait.
3. If a request waits (menu open or inserting): take it when a frame carrying the row has been published (`am_fb_panel_row_published`, 6.4) **or** at the 6th field after first sight (`g_dm_fields - g_dm_first_field >= AM_DM_TAKE_BOUND_FIELDS`), counting `dm_take_late` only when the bound, not the publication, took it. At the take the same tests of step 2 are made again on that field's facts. `prev` = `current` before the take; a menu take sets `current` by the requested entry's name (`am_disk_select_set_current`); then `o = ks_disk_swap(m, name)` and `ks_dm_apply(prev, o)`.
4. Write the view (`drv_view`) every field the menu is not closed (and in the field it closes), then the outcome if there is one (`drv_outcome`), then render (6.6). A closed menu costs the poll only.
5. Prints (UART, core 0): `[R0564] menu opened at field <f>` when the poll first shows `state != CLOSED` after a closed field, `[R0564] menu closed at field <f>` on the reverse (the host group has no UART); the swap's prints are today's.
6. **The status tokens** (C-10), appended to the status line **after ` kbd_host_reserved=<n>`, under the option**: ` dm_opens=` ` dm_withheld=` ` dm_released=` ` dm_dropped=` ` dm_orphan=` (the five filter counters, read through `am_disk_menu_counters`, 5.6) and ` dm_take_late=` (`g_dm_take_late`).

**The boot, factored so that the tests can reach it** (C-8; the boot is `ks_storage_load`, `main.c:1913`, the walk `:2018`, the load `:2020`, the lookup `:2033`, the insert `:2046-2062`, which T-SWAP cannot extract whole). Two small statics are factored out of it and extracted by T-SWAP: `ks_catalogue_boot(void)` = `am_disk_select_init`, the listing walk, `am_disk_select_sort`, the `[R0564] catalogue <i>: <name>` prints (the current `:2017-2019` plus the new calls, in that order); and `ks_catalogue_boot_drive(int found)` = `g_df0_drive = found ? CATALOGUED : FOREIGN`. `ks_storage_load` then reads: `ks_catalogue_boot();` -> `am_disk_io_load(...)` (a failure returns with `g_df0_drive` still `EMPTY`) -> `found = am_disk_select_set_current(...)` -> the insert -> `ks_catalogue_boot_drive(found)` **only after the insert's success test**. `tests/check_component_observation.sh` row (13) gains a clause pinning that call order inside `ks_storage_load` and that `g_df0_drive` has no other writer (4.5's table).

---

## 5. The menu unit (`src/hal/rpi4/am_disk_menu.{c,h}`)

Portable (no MMIO, no I/O, no allocation, no file-scope state), compiled in the image and in the host tests. It includes only `<stdint.h>`, `<stdbool.h>`, `<stddef.h>`, `aminds/am_kbd_model.h`, `aminds/am_pointing_model.h`, `aminds/am_input_port.h` and its own header. It calls **no** `am_disk_swap_*`, `am_disk_io_*`, `am_disk_select_*`, `am_storage_*` or UART function and reads no `am_disk_select_t`, `am_disk_swap_t` or `g_df0_drive` (ADR D3.4, R2-2 (a)); what it knows of the drive and the catalogue is the view.

### 5.1 Host-group functions (ADR-0068 A1 `[host]`)

```c
void am_disk_menu_init(am_disk_menu_t *m);                                                      /* wiring */
int  am_disk_menu_filter_key(am_disk_menu_t *m, am_input_port_t *port, am_kbd_event_t ev);      /* 1 = push it */
int  am_disk_menu_filter_pointing(am_disk_menu_t *m, am_input_port_t *port, am_pointing_event_t ev);   /* 1 = push it */
int  am_disk_menu_reset(am_disk_menu_t *m, am_input_port_t *port);   /* closes first (D2.7), returns 1: the RESET is pushed after */
void am_disk_menu_host(am_disk_menu_t *m, am_input_port_t *port, uint8_t fn);   /* AM_PKT_HOST_MENU: toggle */
void am_disk_menu_host_step(am_disk_menu_t *m, am_input_port_t *port);   /* reads the outcome word; closes on ARMED/SAME */
void am_disk_menu_counters(const am_disk_menu_t *m, am_dm_counters_t *out);   /* [host] read, for the status line */
```

Every push into the port is made by these functions (called from the four sinks and `kbd_input_poll`), never from `main.c` (ADR D2.1, R2-3).

### 5.2 The filter (ADR D2; rules carried from `filter_proto.c`)

- **Closed:** every key event passes except a BREAK whose code is owned (dropped, bit cleared, `dropped++`). A MAKE clears its code's `owned` bit and passes. A keyboard STATUS ATTACHED clears the whole of `owned` in every state, before the state is tested, and passes (`filter_proto.c:124-128`). Pointing events pass; BTN and SW update `btn_wire` and `sw_wire`. **A DEV_STATUS detach (bit 0 clear) clears its class's wire word in every state, closed included** (bit 1 clear: BTN; set: SW; C-6, a refinement of D2.5): a mouse unplugged with a button held while the menu is closed leaves the model's own state cleared (`src/machine/am_pointing_model.c:304-326`), and a stale `btn_wire` would be re-pressed by the next open-then-close, the very hazard D2.5 names.
- **Open (F12 while closed):** `state = OPEN`, `awaiting_view = 1`, `view_seq_at_open = view.view_seq`, `status = NONE` **unless a request is still unanswered (`(req >> 16) != (out >> 16)`), in which case `status = INSERTING`** (C-5 (a)), `caps_pending = none`, `opens++`. `am_input_port_release_held(port, 0x62, attempted)`; every code in `attempted` becomes owned and `released += n` (a refused BREAK included: the recovery delivers it and the later physical BREAK is dropped as owned). If `btn_wire` is non-zero push BTN 0; if `sw_wire` is non-zero push SW 0.
- **While open:** no key event reaches the queue (`withheld++`). A MAKE sets `owned[code]` and goes to the menu's key handler (5.4); a BREAK clears it; a Caps Lock edge (`0x62`) only records `caps_pending`. DX and DY are dropped; BTN and SW update the wire words and are dropped; DEV_STATUS passes (its detach clears the wire word as above). **Order of the key clauses (N-6):** the Caps Lock test comes **before** the `owned` update, so Caps Lock is never owned (`filter_proto.c:130`); its edge only records `caps_pending`. Keyboard STATUS passes (ATTACHED clears `owned`).
- **Close (F12, Esc, outcome `ARMED` or `SAME` of a Return, RESET):** `state = CLOSED`; if `caps_pending` differs from `am_input_port_key_down(port, 0x62)` push the Caps edge; push BTN and SW with the wire words if non-zero (states, not edges). Keys still physically held stay owned; their BREAKs are dropped later. **Rule: a release of a key the guest never saw pressed is dropped.**
- `orphan` counts a BREAK the filter forwards for a code with `am_input_port_key_down` false (expected 0 **only with the menu used, no SEQ gap and no refusal**: after a gap the bridge still emits the physical BREAK, `src/hal/am_input_bridge.c:109-111`, for a code the recovery already released, so `orphan > 0` after a gap is not a menu fault; N-10).

### 5.3 The state machine

| state | event | action |
|---|---|---|
| CLOSED | host MENU | open (5.2) |
| OPEN, `awaiting_view` | any key except F12, Esc, RESET | ignored (withheld, owned) |
| OPEN, `awaiting_view` | `host_step`/key handler finds `view.view_seq != view_seq_at_open` | `cursor = view.place` (clamped to `count - 1`; 0 if `count == 0`), `awaiting_view = 0` |
| OPEN | Up / Down | `cursor` moves by one, wrapping at the ends |
| OPEN | Left / Right | page back / forward: `cursor` moves by `AM_DM_PAGE`, keeping its row in the page, clamped to the last entry; wrapping from the last page to the first and back |
| OPEN | Return, `view.count == 0` | `status = NOCAT` |
| OPEN | Return, `count > 0`, **a request unanswered (`(req >> 16) != (out >> 16)`)** | nothing is posted (an earlier request, posted before a RESET closed the menu, is never overwritten: C-5 (a), D3.5); the status row reads `Inserting` |
| OPEN | Return, `count > 0`, no request unanswered | `req = (next seq, cursor + 1)` in one store; `state = INSERTING`; `status = INSERTING` |
| OPEN | Esc, F12 | close |
| INSERTING | any key but RESET (F12, Esc included), before and after the take | ignored |
| INSERTING | RESET | close (the filter's pushes), then the RESET; the request stays posted; its outcome is later only consumed (`seen`) by a closed menu |
| INSERTING | `host_step` finds `out.seq == req.seq` and `out.seq != seen`, outcome `ARMED` or `SAME` | `seen = out.seq`, close |
| INSERTING | same, any refusal | `seen = out.seq`, `state = OPEN`, `status = ` the refusal's status value, the cursor stays on the entry asked for |
| CLOSED | `host_step` finds a new outcome | `seen = out.seq` only |

`host_step` runs once at the end of `kbd_input_poll`; it also resolves `awaiting_view` (so a view written in the field is seen without a key). `kbd_input_poll` runs about 28,000 times a second (`kbd_input.c:195-197`), so **`host_step`'s closed path is one load and one compare** (`state == CLOSED` and `(out >> 16) == seen`: return); the work is done only when the menu is not closed or an outcome is new (N-9; boot 2 measures it). The first key after the view is decoded against the placed cursor.

### 5.4 Key handler and keys

The key codes of 4.1. Every key other than those is ignored by the menu and still withheld from the guest (D2.5). The decode of Up, Down, Left, Right and Return acts on a MAKE only; auto-repeat of a held key is not provided by the firmware (a press is emitted once, `am_hid_report.c:163-169`), so a held arrow moves once; this is the shipped keyboard's behaviour and is not changed.

### 5.5 Pure text functions (no member read; the menu header's third group `[pure]`)

```c
typedef struct { const char *(*entry)(void *ctx, unsigned index); void *ctx; const char *foreign; } am_dm_names_t;
#define AM_DM_ATTR_TEXT 0u
#define AM_DM_ATTR_BAR  1u    /* the cursor row: inverse */
#define AM_DM_ATTR_RULE 2u    /* a separator */
/* Composes text row `row` (0..15) of the panel into out[80] (ASCII and bytes >= 0x80 as they are; the renderer maps what is
 * outside 0x20..0x7E to the substitute glyph) and returns the row's attribute. hv: the host half (state, status, cursor),
 * v: the view, n: the catalogue's names as the driver reads them. `answered` (C-1, ADR D3.4): the outcome that answers
 * the posted request (am_disk_menu_drv_answered), or AM_DM_OUT_NONE. When it is not NONE it OVERRIDES hv->status for the
 * status row (blank for ARMED and SAME), so `Inserting` is never drawn for a request already answered (SAME, REFUSED_PENDING
 * and REFUSED_HASH are answered at first sight). The cursor drawn is hv->awaiting ? clamp(v->place) : hv->cursor (N-8: the first
 * render after an open does not use the stale cursor). Pure: no state. */
unsigned am_dm_row_text(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t answered,
                        const am_dm_names_t *n, unsigned row, char out[80]);
```

The names come only through `n->entry`, which the driver implements over `am_disk_select_t`; the unit never includes `am_disk_select.h`. The `[pure]` functions read no member of `am_disk_menu_t`.

### 5.6 The new structure-check row (ADR D3.4, Amends 10a)

`tests/check_component_observation.sh` gains a row for the menu unit, modelled on `am_disk_swap`'s (`:2397-2434`): R1 (no `am_disk_swap_`, `am_disk_io_`, `am_disk_select_`, `am_storage_`, UART or board identifier; `am_input_port_` is allowed); R2; R3 (no file-scope non-const state); R4 (every member exactly one tag, `[host]` or `[driver]`, the sets of section 4.2 pinned; every function in a group, `[host]`, `[driver]`, `[pure]` or wiring; a group writes only its own tag's members; the cross-group reads exactly two: `am_disk_menu_drv_poll` reads the five `[host]` members it names (`req`, `state`, `cursor`, `status`, `awaiting_view`), and **`am_disk_menu_counters` is named in the row as the one diagnostic read** of the five `[host]` counters, called from `main.c`'s status line (the precedent is `main.c` reading `kbd_input_bridge()`'s counters, `main.c:2483-2492`; C-10); the host group reads the view and `out` and no other `[driver]` member); R6; R7. The `kbd_input.c` row and `main.c`'s disk-path row (13) are amended as ADR D2.1 and D3.4 say (row (13): `ks_field`'s order gains `ks_menu_step` right after the gesture's block, inside "the swap request"; `g_df0_drive`'s writers pinned to section 4.5's places; `ks_disk_swap`'s call order, R10 (h), unchanged).

---

## 6. The catalogue and the panel

### 6.1 Text layout of the panel (80 x 16 cells, 8 x 8 glyphs at 1 column x 2 rows a pixel: 640 x 256 framebuffer pixels)

| text row | content | attribute |
|---|---|---|
| 0 | title: ` DF0: choose a diskette` left; the position `n/N` (1-based `cursor + 1` / `count`, right-aligned to cell 78) right; nothing else (no product name, version or counter) | TEXT |
| 1 | the drive row (below) | TEXT |
| 2 | separator | RULE |
| 3..12 | the list: 10 rows of the cursor's page (`page = cursor / 10`; row `r` shows entry `page * 10 + r - 3`); cells 0-1 blank, the name from cell 2; past the last entry the row is blank | BAR for the cursor's row, else TEXT |
| 13 | separator | RULE |
| 14 | the status row (below) | TEXT |
| 15 | help: `Up/Down move  Left/Right page  Return insert  Esc/F12 close` (59 cells; revision 3, section 14 item 7) | TEXT |

**The drive row**, by the drive word (ADR D3.3): `CATALOGUED` and not busy: `DF0: <name>`; busy: `DF0: empty - <name> is being inserted` (name = the incoming entry, `view.current`); `FOREIGN`: `DF0: <power-on name> (not in the catalogue)` (the name is `n->foreign`); `EMPTY`: `DF0: empty`.

**The status row** (ADR D3.3, D7.2; `<drive name>` is the name the drive row shows):

| `status` | text |
|---|---|
| `NONE` | blank |
| `NOCAT` | `no diskette in /aminds/disks` |
| `INSERTING` | `Inserting <name of the requested entry>` (`hv.req_index_plus1 - 1`; the cursor can differ after a reopen) |
| `REFUSED_PENDING` | `DF0: empty - <incoming> is being inserted` (the ADR's text; `<incoming>` = `view.current`) |
| `REFUSED_EJECT` | `eject refused: <drive name> stays in` |
| `REFUSED_KEPT` | `kept: not saved to the card` |
| `EMPTY_LOAD` | `load failed: DF0 is empty` |
| `EMPTY_ARM` | `swap refused: DF0 is empty` |
| `REFUSED_HASH` | `this image keeps its diskette` |

The panel never shows emulator state (Q1 a): no field count, ratio, temperature, version or image name.

**A name too wide for its row** (the drive row and the status row add words around a name of up to 63 characters; ADR D6.5 covers the list row only): the name is cut so that the whole row is 80 cells, its last shown cell replaced by the substitute glyph (a hollow box, D5.1); the catalogue keeps the whole name. A list-row name never needs the cut (2 + 63 <= 80).

> **[Amended by ADR-0086 A2 (R0569), RATIFIED 2026-11-23 by his answers (risposte.md); text at commit TEXTCOMMIT.]** The name bound is now 255 characters (A2.1), so a list-row name of 79 to 255 characters **does** need the cut: its first 77 bytes in cells 2-78 and the substitute glyph in cell 79 (A2.3, `releases/R0569_Disk_Menu_Long_Names/specs/long_names.txt` 2.2); a name of up to 78 characters is drawn as before, byte for byte.

### 6.2 `am_fb_rpi4.{c,h}`: constants, state, the panel line function, the switch (revision 3: ADR-0086 A1)

**Constants:** unchanged from revision 2 (`AM_FB_PANEL_*` spelled once in `am_fb_rpi4.h`), plus `AM_FB_PANEL_SHOWN_X 0x80000000u` (already at `c04efd0b`).

**`fb_on_line` (`am_fb_rpi4.c:890`) is not edited.** The `#ifdef AMINDS_DISK_MENU` block that `c04efd0b` added after `row = …` is removed, and so is `fb_panel_line`. T-ID (f) checks the text against `a2b1e900`'s.

**State:** members at the end of `am_fb_rpi4_t`, outside every `#ifdef` (R0550's rule; a zero struct means "no panel"). Three panel members, as revision 2, and **four `[wiring]` pointers** (C-9):

```c
struct am_fb_panel *panel;              /* NULL: no panel attached; set once at wiring */
uint32_t panel_top_x;                   /* LATCHED: 0 hidden; shown AM_FB_PANEL_TOP ^ AM_FB_PANEL_SHOWN_X */
uint32_t panel_buf;                     /* LATCHED buffer index */
am_display_sink_t *panel_sink;          /* [wiring] the sink whose on_line member the latch switches; NULL: no switch */
am_display_line_fn panel_line_closed;   /* [wiring] the sink's on_line as am_fb_rpi4_sink built it (fb_on_line, or fb_on_line_c0p) */
am_display_line_fn panel_line_open;     /* [wiring] fb_on_line_panel, or fb_on_line_panel_c0p (probe images) */
am_display_line_fn panel_base;          /* [wiring] the base the panel function draws through: fb_on_line, unbracketed */
```

**The panel line function** (`static`, under `AMINDS_DISK_MENU`, placed after `fb_on_line` in the file; T-ID (d) checks the entry modulo 64, which LTO's placement decides, N-2):

```c
static void fb_on_line_panel(void *ctx, const am_display_line_t *line)
{
    am_fb_rpi4_t *fb = (am_fb_rpi4_t *)ctx;
    if (fb == NULL) return;        /* UNREACHABLE (N-4): the sink's ctx is the driver (am_fb_rpi4_sink, s.ctx = fb), and the latch installs
                                      this function on that sink only; it is the one path that would skip the base's frame-hash tap */
    fb->panel_base(ctx, line);     /* the base, through the pointer ONLY: no direct call to fb_on_line (A1.1; T-ID (e)) */
    if (!fb->ready || line == NULL || fb->panel == NULL) return;
    /* top, as fb_on_line computes it (window row, LACE weave); return outside the window */
    if ((top - (fb->panel_top_x ^ AM_FB_PANEL_SHOWN_X)) >= AM_FB_PANEL_H) return;   /* not a panel row */
    /* back_off and row, as fb_on_line computes them (started mode: fc.d; not started and double-buffered: back_parity's half;
       single-buffered: 0), WITHOUT fc_rows_after_marker's increment (the base already counted the row); T-PANEL pins both (C-8) */
    /* px0 = (pres_cols - AM_FB_PANEL_W) / 2; src = buf[panel_buf] + ((top - AM_FB_PANEL_TOP) >> 1) * AM_FB_PANEL_W */
    /* LACE set: row's [px0, px0 + 640) = pal[src[x]]; LACE clear: row and row + pitch with the same values (two explicit loops, no
       per-pixel test) */
}
```

- **The pixel rule** equals revision 2's five ranges (A1.1).
- **The frame hash:** the base's first statement (`am_fb_rpi4.c:908`) runs before every panel store.
- **Probe images (`AM_CORES_C0P`):** `fb_on_line_panel_c0p(ctx, line)` = `t0 = c0p_begin(); fb_on_line_panel(ctx, line); c0p_end_inner(C0P_DRAW, t0);`, the form of `fb_on_line_c0p` (`am_fb_rpi4.c:1044-1049`). `panel_base` is the unbracketed `fb_on_line` in every image, so `C0P_DRAW` brackets once a line, menu closed or open.
- **The R-PO stage's replica sinks** do not get the panel (unchanged).

### 6.3 `am_disk_select.{c,h}`: the bound, the sort, the prints

- `AM_DISK_SELECT_MAX` becomes `256u` (the header's comment gives D6.1's reason). `AM_DISK_SELECT_NAME` stays 64u. `am_disk_select_t` grows to about 16.4 KB (it is the file-scope `g_disk_select`, `kbd_input.c:54`, in .bss).
  > **[Amended by ADR-0086 A2 (R0569), RATIFIED 2026-11-23 by his answers (risposte.md); text at commit TEXTCOMMIT.]** `AM_DISK_SELECT_NAME` is `256u` (A2.1: `FF_LFN_BUF + 1`) and `am_disk_select_t` is about 65.5 KB (65,548 B), not 16.4 KB (A2.4).
- `void am_disk_select_sort(am_disk_select_t *s)`: an in-place **insertion sort** by `strcasecmp`-style ASCII order (bytes compared as unsigned; only `A-Z` folded to `a-z`; no locale), ties broken by byte-exact comparison so the order is total and stable; leaves `current` at 0 and `pending` untouched. **It is a separate function, not folded into `am_disk_select_add`**, so R0479's tests, which add names and expect directory order (`releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c`), are unchanged. At most 32,640 comparisons at 256 entries (ADR D6.4, computed).
- `int am_disk_select_refusal(const am_disk_select_t *s, const char *name)`: 0 if `name` would be accepted, `AM_DS_REFUSE_FULL` (1) if `count >= MAX` (checked first, as `am_disk_select_add` does, `am_disk_select.c:56`), `AM_DS_REFUSE_LONG` (2) if the name is 64 or more characters. `ks_catalog_entry` (`main.c:1851-1875`) calls it when `am_disk_select_add` returns 0 and prints `[R0564] not in the catalogue: <name> (full)` or `(name too long)` (ADR D6.2); a name is still refused, never truncated.
  > **[Amended by ADR-0086 A2 (R0569), RATIFIED 2026-11-23 by his answers (risposte.md); text at commit TEXTCOMMIT.]** `AM_DS_REFUSE_LONG` is given for a name of **256** or more characters (A2.2); a name of 64 to 255 characters is accepted.
- In the boot (`main.c:2017-2020`): `am_disk_select_init`, the walk, **`am_disk_select_sort(kbd_input_disk_select())`, then the print loop `[R0564] catalogue <i>: <name>` (i = 1..N, G1-8)**, then the boot load (`:2020`); the lookup at `:2033` therefore finds a sorted index. The sort precedes the lookup because `current` is an index (ADR D6.4, R2-1).
- The gesture (`am_disk_select_take`, `am_disk_select.c:152-170`) is unchanged and cycles the sorted order.

### 6.4 The latch and the render's drawing state (revision 2: C-11, C-12, N-11)

The type is **declared in `am_fb_rpi4.h`** (C-11: `am_fb_rpi4_t` holds a pointer to it and the fb driver must not depend on the menu header); the object `static am_fb_panel_t g_panel;` is defined in `main.c` (file scope, .bss) and attached once with `am_fb_rpi4_panel_attach(&g_fb, &g_panel, &g_fb_sink)`, which sets `fb->panel`, `p->fits`, `p->pal` and the four `[wiring]` pointers of 6.2 (wiring, single-threaded).

```c
typedef struct am_fb_panel {
    uint8_t  buf[2][AM_FB_PANEL_BYTES] __attribute__((aligned(64)));   /* 163,840 B: the panel, double-buffered */
    uint32_t pal[16];                          /* index -> XRGB8888, from the 12-bit values by expand_12_to_xrgb8888 (wiring) */
    char     cell[AM_FB_PANEL_ROWS][AM_FB_PANEL_COLS];   /* the logical text rows now on the panel (1,280 B)      [render] */
    uint8_t  attr[AM_FB_PANEL_ROWS];                      /*                                                      [render] */
    uint16_t stale[2];                         /* per buffer, one bit a text row: rows the buffer lacks             [render] */
    uint8_t  want;                             /* the menu is open or inserting                                    [render] */
    uint8_t  fits;                             /* the grant holds the whole panel: width >= px0 + W, height >= TOP + H  [wiring] */
    uint32_t rseq;                             /* renders completed                                                [render] */
    uint32_t mark_seq;                         /* renders that drew a new Inserting row                            [render] */
    uint32_t lseq;                             /* `rseq` as of the last latch that swapped                           [latch] */
    uint8_t  back;                             /* the buffer the next render draws into; the other is the latched one   [latch] */
    uint32_t latched_mark;                     /* `mark_seq` as of the latch that carried the Inserting row          [latch] */
    uint8_t  carried;                          /* a latch has carried the Inserting row                              [latch] */
    uint8_t  published_nf;                     /* a later latch point has been reached (the non-flip rule)           [latch] */
    uint64_t row_latch_head;                   /* fb->fc.head at the carrying latch (flip images)                     [latch] */
} am_fb_panel_t;
```

**One writer per word** (N-11; the form D3.4 uses for the menu): every member carries `[render]` (written only by `am_fb_panel_set_row`/`_render`/`_show`/`_hide`, called from `ks_menu_step`), `[latch]` (written only by `am_fb_rpi4_panel_latch`) or `[wiring]`. The render and the latch are two core-0 contexts in program order; the sequence numbers `rseq`/`lseq` and `mark_seq`/`latched_mark` carry what revision 1's `swap_pending` and `mark` (each written by both) carried. The 12-bit values come from `AM_FB_PANEL_RGB12[4]` (section 8) through the same `expand_12_to_xrgb8888` the Denise table uses (`am_fb_rpi4.c:430`, `:846`), so a panel colour and a Workbench colour of the same value are the same XRGB word.

`void am_fb_rpi4_panel_latch(am_fb_rpi4_t *fb)` (core 0; no core-2 load, no clean, no mailbox, no UART, no wait, no write to a machine object):

```
if (fb->panel == NULL) return;
if (p->rseq != p->lseq) { p->back ^= 1u; p->lseq = p->rseq; }          /* a render completed since the last latch: swap */
fb->panel_top_x = (p->want && p->fits) ? (AM_FB_PANEL_TOP ^ 0x80000000u) : 0u;     /* the two words of ADR D4.3 */
fb->panel_buf   = p->back ^ 1u;
if (fb->panel_sink != NULL) fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;   /* revision 3 (A1.3): the switch */
if (p->mark_seq != p->latched_mark && fb->panel_top_x != 0u) {        /* the first latch that carries a new Inserting row */
    p->latched_mark = p->mark_seq; p->carried = 1u; p->published_nf = 0u;
    p->row_latch_head = fb_flip_started(fb) ? fb->fc.head : 0u;        /* one load of core 0's own word, one store */
} else if (p->carried) { p->published_nf = 1u; }                       /* a later latch point */
```

`fb_flip_started(fb)` is `fb->fc_on` (`am_fb_rpi4.h:191`) in an `AM_CORES_FLIP` build, else 0 (`fb->fc` exists only under `AM_CORES_FLIP`, `:192`).

**Revision 3 (ADR-0086 A1): the attach, the switch, and what the latch writes.** Revision 2's paragraph "What the latch writes, stated exactly (C-12)" is replaced by the following.

- **The attach becomes `void am_fb_rpi4_panel_attach(am_fb_rpi4_t *fb, am_fb_panel_t *p, am_display_sink_t *sink);`** (wiring, after `am_fb_rpi4_init` and after the sink was filled).
  - It sets `fb->panel`, `p->pal` and `p->fits`, as now.
  - It sets `fb->panel_sink = sink`, `fb->panel_line_closed = sink->on_line`, `fb->panel_line_open = fb_on_line_panel` (`_c0p` in probe images) and `fb->panel_base = fb_on_line`.
  - `main.c` calls it once, `am_fb_rpi4_panel_attach(&g_fb, &g_panel, &g_fb_sink);`, after `g_fb_sink = am_fb_rpi4_sink(&g_fb);` (`main.c:4028`) and before `guest_run_kickstart` (`main.c:4050`).
- **The latch gains one statement, after `fb->panel_buf = …`:**

  ```
  if (fb->panel_sink != NULL) fb->panel_sink->on_line = (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed;
  ```

  - It writes the `on_line` member only, never `on_frame` or `ctx`, and never NULL (the two values are set at wiring).
  - The call points are unchanged: `ks_cut`'s lace gate after `fc0_cut` (`main.c:2097-2098`), and `gov_present_gated`'s gate after the flip or `fc_cut_publish` (`main.c:1436-1453`).
- **The exact write list (C-12, extended):**
  - the two latched words, every latch;
  - **the sink's `on_line` member, every latch (a HAL object, `g_fb_sink`, `main.c:830`)**;
  - `back` and `lseq` after a completed render;
  - in the `Inserting` flow only, `latched_mark`, `carried`, `published_nf` and `row_latch_head`.
- **The dated corrections, rewritten with this list:** `ks_cut`'s comment (as `c04efd0b` wrote it) and ADR-0084's note at `0084:311` (Amends row 23a). The second was not applied at Gate 3, an omission of `c04efd0b` recorded here; A1's ratification applies it.
- **Unchanged:** `am_fb_rpi4_panel_row_published` and the render's functions.

`int am_fb_rpi4_panel_row_published(const am_fb_rpi4_t *fb)` (pure core-0 reads): 0 unless `p->carried && p->latched_mark == p->mark_seq`; then, flip started: `fb->fc.head - p->row_latch_head >= 2` (the first publication after the latch can be of the buffer closed at that latch's own cut; the second is of a buffer whose every row was drawn after it); otherwise `p->published_nf` (a latch point later than the carrying one was reached). The rule may claim publication a field late, never early (ADR D7.3), **with one exception recorded (N-7):** in the not-started, calibrated-vsync fallback, the deferred flip (`vs_poll`) runs from `ks_drain` and the paced loop (`main.c:1556`, `:2700`), not from `hal_wait_cb` (`:399-403`), so the flip of the `Inserting` unit may not have happened before the load's stop; "never early" does not hold on that path, which is a fallback only. It is recorded under R-DM-STOPFRAME (section 12.1).

### 6.5 The render (`ks_menu_step`, core 0, into the back buffer)

```c
void am_fb_panel_set_row(am_fb_panel_t *p, unsigned text_row, const char cells[80], unsigned attr);   /* logical: marks the row changed if it differs */
unsigned am_fb_panel_render(am_fb_panel_t *p);   /* draws changed rows and the back buffer's stale rows; returns the number of text rows drawn */
void am_fb_panel_show(am_fb_panel_t *p);         /* at open: both stale masks full, cell[] cleared, want = 1 */
void am_fb_panel_hide(am_fb_panel_t *p);         /* want = 0 (no erase: every window row is redrawn each field, ADR Context 10) */
```

`am_fb_panel_render` draws into `p->buf[p->back]` the rows `changed | stale[back]`, clears `stale[back]`, sets the changed rows in `stale[back ^ 1]`, and does `rseq++` if it drew anything (the latch, not the render, moves `back`). The bound is ADR D4.6's: with *k* renders into the back buffer between two latches, each of *c* changed rows, a render draws at most *k·c + c* rows and never more than 16. A text row draws 8 index rows x 640 bytes: glyph rows from the font of section 7, 8 pixel bytes per cell per glyph row: foreground index 1 and background 0 for TEXT, 0 and 3 for BAR; for RULE the whole text row is index 0 except index rows 3 and 4, filled with index 2 across all 640 columns. A byte outside `0x20..0x7E` draws the substitute glyph (7).

Several keys decoded in one field cost one render (the union of their rows, D4.6): the composer runs once per `ks_menu_step`.

`void am_fb_panel_mark(am_fb_panel_t *p);` (revision 3, section 14 item 3): `mark_seq++`, the one writer of `mark_seq`, called by `ks_menu_step` after the render when 6.6's rule says a new `Inserting` row was drawn; so every `[render]` member is written by an `am_fb_panel_*` function.

### 6.6 What `ks_menu_step` composes and when

At each field with `hv.state != CLOSED` (or when it just became CLOSED): `answered = am_disk_menu_drv_answered(m, hv.req_seq)` (C-1); `am_dm_row_text` for the 16 rows with `am_dm_names_t.entry` reading `kbd_input_disk_select()->name[i]` and `->count` (C-3) and `foreign = AM_KS_DISK_IMAGE` (`main.c:1679`), then `am_fb_panel_set_row` per row, then `am_fb_panel_render`; **after the render, if the effective status is `INSERTING` (`answered == AM_DM_OUT_NONE` and `hv.status == INSERTING`) and the status row changed, `am_fb_panel_mark(p)` (revision 3: the function of 6.5); a request answered at first sight (`SAME`, `REFUSED_PENDING`, `REFUSED_HASH`) therefore never draws `Inserting` and never sets the mark** (C-1). On the first field with `state != CLOSED`, `am_fb_panel_show` precedes it; on `CLOSED`, `am_fb_panel_hide`. The panel's pixels never exist while `want` is 0.

---

## 7. The font

Files:

| file | role |
|---|---|
| `src/hal/rpi4/am_menu_font.txt` | **the drawing, the source**: 96 glyphs |
| `tools/gen_menu_font.py` | the generator and the rule checker (`python3 -I`); `--check` regenerates to memory and exits non-zero if the committed table differs |
| `src/hal/rpi4/am_menu_font.c`, `am_menu_font.h` | the generated table: `const uint8_t am_menu_font[96][8]`; `am_menu_font_glyph(uint8_t ch)` returns the row pointer (0x20..0x7E: index `ch - 0x20`; anything else: index 95, the substitute) |

Drawing format: `#` an ink pixel, `.` blank; a glyph is a header line `@XX name` (`XX` the code in hex for `0x20..0x7E`, or `@sub` for the substitute) followed by exactly eight lines of eight characters; blank lines and `;` comment lines between glyphs. The first lines are the **rules and the provenance statement** (D5.3 (2), (3)), written before any glyph. Bit 7 of a table byte is the leftmost column. 96 glyphs in order.

The generator **enforces the rules mechanically**: exactly 96 glyphs in order with the expected headers; each glyph exactly 8 x 8; **column 7 empty in every glyph** (the horizontal gutter); **row 7 empty except for the glyphs `g j p q y`** (the descender row); nothing else is mechanical (stroke widths, legibility: his eye at boot 4). It writes the table with a header comment carrying the sha256 of the drawing file and the generation line, and **no hand-typed hex exists anywhere**.

The provenance steps (ADR D5.3) are Gate 3's work and are listed here only to fix the files: (1) the drawing is drafted by Claude at Gate 3 in one commit, with the statement that no font file or font image was opened while drawing (certifying what was opened, not the drafter's recall, D5.3 (3)); (2) `releases/R0564_Disk_Menu/tests/host/font_compare.py`, `docs/gate0/font_compare.py` extended to the 96 glyphs, to every 8x8 PSF font installed on the build machine, listing per font the identical glyphs and **per glyph the least distance over shifts of one column and one row each way**, printing distances and font names only; its output `releases/R0564_Disk_Menu/docs/font_compare_out.txt` is committed; (3) his judgement at boot 4 is the last step. Not seeded from `flip_cal.c`; not Topaz; no ROM bytes. **Notes (N-14):** the underscore must sit in row 6 under D5.3 (2)'s rule (only `g j p q y` may use row 7), and the card's names use it (`demo_Wb13_1.adf`), so its legibility is judged at boot 4. **(N-13)** The sort's byte-exact tie-break (6.3) can never fire on a FAT directory, which cannot hold two names that differ only in case; it is kept for totality and is harmless.

---

## 8. The four Workbench 1.3 colours (Q11 a: "cited from the RKM at Gate 1")

**Search.** The project's Authorized Technical Ground Truth for the machine is the Amiga Hardware Reference Manual, the ROM Kernel Reference Manuals and the MC68000 PRM (Manifest 4.3.1, `Aminds_Development_Manifest_v2.2.md:700-710`). This session looked, on this machine and in the repository, for any text or PDF copy of them or of Workbench documentation:

- `docs/` holds `A500_R6 Glossary 1989.pdf`, ADRs and research notes; no AHRM or RKM text, no `docs/sources/`. `grep -rIl -i workbench docs releases src include tests tools` finds only prose about the *Workbench 1.3 title* (the acceptance disk), not a palette.
- `find / -iname '*.pdf'` finds the Arm ARM (`/home/francesco/aminds-sources/ddi0487/`), the glossary, the MC68000 manuals under `/home/francesco/aminds-build/r0563-gate0/src_pdf/` (68000 user manual and PRM: no Amiga software palette) and third-party icon PDFs. No RKM, no Workbench manual.
- The release records cite the AHRM by node (`node0067`, `node0085`, ...): that node corpus is the ADCD 2.1 online set (`http://amigadev.elowar.com/read/ADCD_2.1/`, see `releases/R0564_Disk_Menu/docs/sources/intuition_keyboard_pointer.txt`, written by the main session). This session fetched **every node of its `Libraries_Manual_guide` (1,559 nodes, plain `http`; the site's TLS certificate has expired, so `WebFetch` refuses it)** and searched them for a default Workbench palette: the Preferences chapter (`node0224`) declares `UWORD color0..color3` under "Workbench Screen colors / Standard default colours" and gives **no values**; `node0322` says only that a ViewPort takes "the user's default Workbench colors"; a search for the candidate hex words found nothing that is a palette. The AHRM (`Hardware_Manual_guide`) was not crawled: it describes COLOR registers, not Workbench's defaults.

**What the repository does carry** are two *observations of the machine running Workbench 1.3*, not citations of a manual: `releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md:100-101` ("the Workbench 1.3 palette (`color0=05A` blue, `color1=FFF` white, orange present, ~7 distinct colours)", the host model), and `releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md:79` (`color00=$005A` on the board). They give two of the four values, `COLOR00 = $05A` and `COLOR01 = $FFF`, and only as read from a running machine; the other two are not stated in numbers anywhere found. **Under the Manifest's rule (6.4, No Fabricated Knowledge) the missing values are not supplied here from memory.** The spec does not state any value as a fact.

**C-14: DECIDED by Francesco 2026-11-17: fall-back 2 below.** His question: may an observation on the host, with his Kickstart 1.3 ROM and the Workbench 1.3 disk, serve as the source for the four colours (Q11) and for the keyboard pointer keys (Q16)? It is recorded as an observation, not as a citation. His answer, as received: *"A"* ("a: osservazione sul PC"). So Gate 3 reads `COLOR00..COLOR03` on the host model after Workbench 1.3 has drawn its screen. It prints and commits the four 12-bit values only, recorded as an observation in `docs/`. The constant cites that record. *(2026-11-17: this paragraph said the decision was pending, true only until he answered. Fixed, not worked around.)* Before it: **C-14 (revision 2): the decision is pending.** Francesco has been asked whether an observation on the host machine counts as the source (fall-back 2 below changes the terms of his Q11 (a) answer, so it is his); this section is otherwise unchanged from revision 1, and no value is supplied until he decides.

**Resolution, in the order proposed:**

1. **Cite an authorized text before Gate 3 starts, if one exists.** The main session or Francesco supplies the page or node of a ROM Kernel Reference Manual or a 1.3-era Commodore manual (e.g. the Workbench 1.3 manual or the 1.2/1.3 RKM Libraries and Devices, which the ADCD 2.1 set does not carry, as the Q16 source record also found) that gives Workbench 1.3's four colours, and the four values are written into the constant below with that citation in the comment. The citation must carry the claim; one that does not is blocking.
2. **If no RKM text carries them**, the fall-back within the Ground Truth rule ("validated observations", 4.3.1): a Gate 3 host tool reads `COLOR00..COLOR03` after Workbench 1.3 has drawn its screen on the machine and prints the four 12-bit values only (no ROM or ADF bytes); the values are recorded as an observation in the release's `docs/`, and **his decision** (the ADR left the palette to him, Q11) is whether that class of evidence stands for this release.
3. Either way, **the code does not change**: one constant, `src/hal/rpi4/am_fb_rpi4.h`:

```c
/* R0564 (ADR-0086 D5.2, Q11 a): Workbench 1.3's four colours as 12-bit RGB, COLOR00..COLOR03. SOURCE: <citation, filled before Gate 3>. */
#define AM_FB_PANEL_RGB12  { /* COLOR00 */ UNSET, /* COLOR01 */ UNSET, /* COLOR02 */ UNSET, /* COLOR03 */ UNSET }
```

`UNSET` is deliberately not a valid initialiser: the build fails until the values are written (the macro is not defined, so a missing citation cannot ship).

**Roles** (index in `pal[]`, the Workbench colour register it takes): 0 = the panel's background (COLOR00); 1 = text (COLOR01); 2 = the separators (COLOR02); 3 = the cursor bar's background, text drawn in index 0 on it (COLOR03). Indices 4..15 are unused and equal index 0. The role-to-register choice is judged on his screen at boot 4 together with the glyphs; if he wants another role table it changes the four-entry mapping and nothing else.

---

## 9. The build option `AMINDS_DISK_MENU`

Placement `src/hal/rpi4/CMakeLists.txt`, after the `AMINDS_CORE0_PROBE` option (`:318`) and its refusals (`:760-773`).

- `option(AMINDS_DISK_MENU "R0564 (ADR-0086): the F12 disk menu - the menu unit and its calls from kbd_input.c, the font, the panel, the per-line test and the latch, the driver's request take; ON by default for every Kickstart-ROM image except the calibration image; OFF is NOT byte-identical to the base image (ADR-0086 D8.2)" ${_aminds_menu_default})` with `set(_aminds_menu_default OFF)` and `if(AMINDS_KICKSTART_ROM AND NOT AMINDS_FLIP_CAL) set(_aminds_menu_default ON) endif()` (the default is computed at the first configure, as R0543's and R0546's are; a build directory keeps the value it first computed: use a fresh, named directory).
- `if(AMINDS_DISK_MENU) add_compile_definitions(AMINDS_DISK_MENU=1)`; the boot-image banner `string(APPEND _img_cfg " disk-menu=on")` **after** ` core0-probe=on` (`:423`) and before the `disk=` token (R0460's rule: every image says which it is).
- **Refusals** (each an `AMINDS_*` FATAL_ERROR in the file's form): `AMINDS_DISK_MENU=ON` without `AMINDS_KICKSTART_ROM` (the panel and the driver step live in the Kickstart loop); `AMINDS_DISK_MENU=ON` with `AMINDS_FLIP_CAL=ON` (the calibration image has no menu, D8.4).
- Sources: `am_disk_menu.c`, `am_menu_font.c` join the board's source list beside `am_disk_select.c` (`:870`), **and** the host targets of section 10, as R0479's comment at `:866-869` requires ("a unit registered in one target only ... fails at the link of the image that actually ships").
- **Under the option:** the menu unit and its calls from `kbd_input.c` (the filter in the three sinks, `sink_host`'s binding), the font, `am_fb_panel_*`, `fb_on_line_panel` (and `_c0p`), the switch in the latch (revision 3), the latch in `ks_cut` and `gov_present_gated`, `ks_menu_step` and the menu's prints and status fields. **Unconditional:** `am_packet.h`'s HOST type, bound and constant; the bridge's fourth sink and two counters; the status line's `kbd_host`; the port's two functions; the bound, the sort and the prints of the catalogue; `ks_disk_swap`'s outcome and `g_df0_drive` with the restore rule. The hash image is built with the menu (D8.3); the calibration image is not.
- **Revision 3 (A1):** "Unconditional" also holds the four `[wiring]` members of 6.2 (outside the `#ifdef`, like every member); the option's help text names "the sink switch" instead of "the per-line test" (N-6); `am_disk_menu.c` and `am_menu_font.c` join the board build by `target_sources(aminds_rpi4_boot PRIVATE ...)` under `if(AMINDS_DISK_MENU)`, right after the source list (section 14 item 10).

---

## 10. Tests: the list, the files, the pass rules

### 10.1 How the tests are built and run (read from the recent releases)

- **Where the files live:** every new test in `releases/R0564_Disk_Menu/tests/host/` (CLAUDE.md: a release's new tests go in its own `tests/`; an older release's harness is reused by inclusion, and an older test file is edited only for an API change or a ratified rule change, in the commit that changes the shape).
- **How they are registered**, the R0559 / R0562 pattern: in the root `CMakeLists.txt`, after R0562's block (`add_test(NAME r0562a_mutants ...)`, `:4087`), `set(R0564_TESTS ${CMAKE_SOURCE_DIR}/releases/R0564_Disk_Menu/tests/host)`, one `add_executable` per C test (`target_include_directories(... ${CMAKE_SOURCE_DIR}/include ${CMAKE_SOURCE_DIR}/src/hal/rpi4 ${CMAKE_SOURCE_DIR}/firmware/rp2040/include)`, `target_link_libraries(... aminds_machine)` only where the machine is needed), one `add_test(NAME r0564_<name> COMMAND ...)`, and, as R0559 did (`:4861-4871`), a `COMMAND` block in the `verify` target and the new targets in its `DEPENDS` list (`:4990`). The mutant runs build a scratch tree and take minutes: registered `DISABLED TRUE` and run by name (`add_test(NAME r0562a_mutants ...)` then `set_tests_properties(... DISABLED TRUE)`, `:4087-4088`).
- **Invocation:** `cmake --build <build-dir> --target verify` (the project's full check) or `ctest --test-dir <build-dir> -R 'r0564_' --output-on-failure`; the build directory is `/home/francesco/aminds-build/<named dir>/` (CLAUDE.md memory: build trees there, board images only in `/home/francesco/aminds-target-images/`). The exact flags of a build are the ones the most recent frozen releases used in their `docs/gate5_freeze.md` (R0559's, R0562's); Gate 3 reads them there and does not guess.
- **Reuse by inclusion:** T-PANEL sources R0550's `releases/R0550_Presented_Area/tests/host/common.sh` (`build_driver`, the scratch copy of `am_fb_rpi4.c` with the two substitutions) from its own `run_panel_tests.sh`; T-SWAP extends R0529's `extract_swap_driver.sh` method with its own extractor in R0564's `tests/host/`.

### 10.2 The list (ADR names)

| name | file (`releases/R0564_Disk_Menu/tests/host/` unless stated) | what it asserts | pass rule |
|---|---|---|---|
| **T-PKT** | `test_dm_packet.c` | the codec round trip with HOST (encode, byte-wise resync + `am_pkt_valid` + decode); every ARG `0x00..0xFF`; `AM_PKT_HOST == 0x0A`, `AM_PKT_HOST_MENU == 0x10`; the bound (`0x0B` invalid, `0x0A` valid); a reserved ARG is ignored by the bridge and `host_reserved` counts it, `host` does not | 0 failures; the 256 ARGs partition into 1 accepted (`0x10`) and 255 reserved |
| **T-OLD** | `test_dm_old.c` (the probe, from `docs/gate0/old_bridge_host_probe.c`); `ref/` (the pins) | built against **verbatim copies of the base bridge** in `ref/`: `ref/am_input_bridge.c` (sha256 `0a8c3ba263f6fbccaa380fd826a115c00136fe555661cf4dd64a1240506df139`, git blob `dff4de9ab2ee55387fd5dbfe3e43f0b5e01b5a25`), `ref/aminds/am_input_bridge.h` (`57b265f722932088e6543a8eddb2a1346e17a4c1a0da52982c7bd57eeddffc0c`, blob `b7f16d7f31b81ac833447b0795202226e283895c`), `ref/aminds/am_packet.h` (`56823cb3351370ef313f90ab7ee42796233db605ca5f3e0aa6e019b3fffc2367`, blob `e91f95d8b36c5f0a91302d7a75b121092a44db20`), `-I ref` before `-I include`; **start-up hashes the three and fails if one differs** (as R0524's T1 pins its reference copy, `releases/R0524_Input_Host_Halves/specs/input_halves.md:314`); then the probe's criterion (only the gap's own recovery events excluded) | for ARG `0x10` (and `0x11`, `0x7F`, `0x80`, `0xFF`): 0 phantoms and 0 losses; for each of the 15 codes `0x01..0x0F`: at least one phantom (the rule of ADR Context 6 checked against the probe); a regression assertion that `AM_PKT_HOST_MENU` is outside `0x00..0x0F` and satisfies D1.2's rule. **ctest runs those ARGs** (about 20 x 589,824 runs, seconds); the all-256 run (44 s) is Gate 4's record |
| **T-FW** | `test_dm_firmware.c` (links `am_kbd_state.c`, `am_packetizer.c`, `am_hid_report.c`, `am_keymap.c`, `am_hostmap.c`, `src/hal/am_input_bridge.c`, as `test_rp2040_firmware`, `CMakeLists.txt:2979`) | F12 (usage `0x45`) gives one HOST packet (type `0x0A`, ARG `0x10`) on the press and none on the release; a repeated identical report gives none; no MAKE or BREAK for F12; the first report after `am_hid_report_init` with F12 held gives one HOST; the rollover rule (no edge from a rollover report); with `host == NULL` F12 gives nothing; the bytes through the packetizer decode to `host == 1` on the Pi bridge. Unchanged and passing: `firmware/rp2040/tests/test_am_keymap.c:174-175` (F11, F12 unmapped as keys) and the unmapped-usage test in `test_am_hid_report.c` | 0 failures; the two older files pass after their `NULL` argument edits |
| **T-BRIDGE** | `tests/machine/test_input_bridge.c` (amended to the new signature, nine calls) and `test_dm_bridge.c` | NULL `on_host` drops, a sink receives `AM_PKT_HOST_MENU` once per packet, `host` and `host_reserved` count, a HOST packet leaves `held[]` and `present` untouched and does not call `release_all`, the SEQ-gap rule before a HOST packet still releases keys | 0 failures; the existing cases pass |
| **T-FILTER** | `test_dm_filter.c` (the prototype `docs/gate0/filter_proto.c` rebuilt on the **implemented units** `am_disk_menu.c` and `src/hal/am_input_port.c`) | P1 identity with the menu never opened (200 of 200 seeds, SEQ gaps included); P2 no orphan BREAK, no stuck key, Caps Lock equal to the RP2040's, buttons released at quiescence; P3 the same with SEQ gaps; P4 no MAKE reaches the queue while open; **plus** (C5): a full queue (4,096 events) and refusals at open (the BREAK refused, the bit left for the recovery, the later physical BREAK still dropped), at close and while open; RESET while open (the close's pushes before the RESET's); keyboard ATTACHED and DETACHED while open; DEV_STATUS attach and detach per class while open (the close then pushes no button of a detached class) **and while closed (C-6: a button held on a mouse that is then detached while the menu is closed is not re-pressed by the next open-then-close)**; **mutants**: forward the owned BREAK; release Caps Lock at open; open without releasing; RESET pushed before the close; a detach not clearing the wire word, **and a detach clearing it only while open**; a MAKE while closed not clearing `owned`; **Caps Lock marked owned** (N-6) | each property 0 violations over 1,000 seeds x 20,000 steps; **every mutant fails** (a mutant that passes is a FAIL) |
| **T-MENU** | `test_dm_menu.c` | the state machine of 5.3: keys, paging at 256 entries (26 pages of 10; the last page has 6); wrap; Return with each drive-word value (`SAME` only from `ks_field`, never from the menu); the request consumed exactly once (`seq` against `taken`); the outcome word for each row of D7.2 (open or closed, the status text); RESET while open; every key but F12, Esc and RESET ignored before the first view after an open (a Return there posts nothing); the inserting state (F12 and Esc ignored before and after the take, RESET closing it with the request still posted and its outcome then consumed while closed); a gesture latched before the open and taken in the same field as the menu's request (the take's re-check gives `REFUSED_PENDING` or `SAME`); D2.6's close on `ARMED` run from `host_step`, never from the driver group; **(C-5 (a)) after RESET closes an inserting menu with its request posted and unanswered, F12 then Return posts nothing (no `req` overwrite, the status reads `Inserting`); (C-1) `am_dm_row_text` with `answered` = `SAME`, `REFUSED_PENDING`, `REFUSED_HASH` never yields an `Inserting` row (the override), and the first render after an open uses `view.place` (N-8)**; `am_dm_row_text` for every row (the strings of 6.1, the cut of a 63-character name, the position `n/N`) | 0 failures |
| **T-CAT** | `test_dm_catalogue.c`; `releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c` unchanged | bound 256 (257th refused, `AM_DS_REFUSE_FULL`); names of 63 characters accepted and 64 refused (`AM_DS_REFUSE_LONG`); the sort (case-insensitive, total order, stable, a card order that is not alphabetical as Context 13's); the sort **before** the boot lookup and the lookup's `FOREIGN` / `CATALOGUED` result (case differing from the card's; past the bound; 64 characters or longer; no `.adf` suffix), **driven through the extracted `ks_catalogue_boot()` and `ks_catalogue_boot_drive()` of 4.5 in T-SWAP's harness (C-8: `test_dm_catalogue.c` links `am_disk_select.c` only, so it covers the unit's own parts: bound, sort, refusal reasons, name lengths; the boot's order is T-SWAP's and row (13)'s)**; the refusal-print texts | 0 failures; `disk_select` (R0479) passes unchanged |
| **T-PANEL** | revision 3 (A1): see "T-PANEL, revision 3" below this table | (below) | (below) |
| **T-HASH** | revision 3 (A1): see "T-HASH, revision 3" below this table | (below) | (below) |
| **T-ID** | revision 3 (A1): see "T-ID, revision 3" below this table | (below) | (below) |
| **T-SWAP** | `test_dm_swap.c`, `extract_menu_driver.sh` (R0529's method: the board's driver text extracted verbatim at build time, `releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh`; extracts `ks_card_write`, `ks_card_load`, `g_ks_card`, `ks_persist`, `ks_disk_swap`, `ks_swap_boundary`, `ks_menu_step` and the restore rule) | both requesters reach `ks_disk_swap`; **each outcome of D7.2, forced through the fake card and the machine, gives the table's `current`, drive word, status text and open-or-closed menu**; the boot with a failed load leaves the drive word `EMPTY`; a failed load followed by a request on the same entry swaps (D5's recovery); the hash image refuses, and `current` is back on `prev` after its refusal **for the gesture too**; a boot whose power-on name is not an entry gives `FOREIGN`, the drive row shows the power-on name, Return on entry 0 swaps (no `SAME`), and a refused eject from `FOREIGN` leaves `FOREIGN`; `SAME` at first sight and at the take; the take made by the 6-field bound when no publication carries the row (`dm_take_late` counted, the bound counting `g_dm_fields`); **(C-1) no `Inserting` row is rendered for `SAME`, `REFUSED_PENDING` or `REFUSED_HASH` at first sight, and `mark_seq` does not advance; (C-5 (b)) a request still pending when the menu is `CLOSED` (RESET) is taken at first sight, calls `ks_disk_swap`, and `dm_take_late` stays 0; (C-4) the hash form: `busy = 0`, `SAME` first, every other request `REFUSED_HASH` at first sight, with no `g_swap` name compiled in; (C-8) the boot: a failed boot load leaves `g_df0_drive` `EMPTY`; `g_df0_drive` is written after the insert's success test only** | 0 failures; the `ks_disk_swap` call order (R10 (h)) unchanged |
| **T-FONT** (ADR Acceptance 12) | `check_menu_font.sh` | `gen_menu_font.py --check` (the table equals the drawing's regeneration; the rules hold); `font_compare_out.txt` exists, lists the shift-tolerant distances, and contains no glyph bits | exit 0 |
| **T-STRUCT** | the existing scripts, amended **where they live** (ADR Consequences) | see 10.3 | every listed check passes after the amendment, each in the commit that changes the shape |

**The three rows replaced by revision 3 (ADR-0086 A1.7, A1.8; the blind Gate 2's C-1, C-2, C-8):**

**T-PANEL**
- **File:** `test_dm_panel.c` + `run_panel_tests.sh`: the scratch copy of `am_fb_rpi4.c` through R0550's `common.sh` `build_driver`, three builds as revision 2, with the base pinned as revision 2's C-9 (`ref/am_fb_rpi4_base.{c,h}`, sha256 and blob as stated there).
- **Closed:** after every latch with the panel hidden, the sink's `on_line` equals `panel_line_closed`, and the rows drawn equal the pinned base's.
- **Open:** every row's bytes equal the base function's except `[px0, px1)` of rows 128..383, which hold the panel's palette values: at 672 and 640 wide, LACE clear and set, short lines, both parities.
- **The copy's re-derived facts (C-8), in each of the three builds:**
  - the panel bytes land in the buffer the base drew into (started mode: `fc.d`; not started and double-buffered: `back_parity`'s half; single-buffered: buffer 0), and no other buffer's bytes change;
  - `fc_rows_after_marker[fc.d]` rises by exactly 1 per window row, menu open or closed.
- **The switch:** `on_line` changes only at a latch (a render between two latches changes neither it nor `panel_buf`), `on_frame` and `ctx` never change, and a grant without `fits` never switches.
- **Also:** the stale masks as revision 2 (*k* = 1, 2, up to 8; *k·c + c*, at most 16); never half a panel in the flip builds; `am_fb_rpi4_panel_row_published`, both rules, never early.
- **Pass rule:** 0 failures in each build.

**T-HASH**
- **File:** `test_dm_hash.c`.
- **Asserts:** the `bh_frame_row` stream is identical with the menu open and closed over a field. That is now by construction: the tap is the base's first statement and the panel function calls the base first; its `ctx == NULL` return is unreachable (6.2). Also `tests/check_board_hash.sh` (12) (`:333-362`) is re-run.
- **Pass rule:** stream equality; the check passes.

**T-ID**
- **File:** `check_fb_on_line_identity.sh --identity BASE_ELF BASE_IMG ON_ELF ON_SRC`, with `tid_identity.py` (both at the commit of this delta).
- **Asserts:** A1.7 (a)-(f):
  - (a) the base `kernel8.img` byte-identical to the shipped file, else not run;
  - (b) exactly one symbol `^fb_on_line(\.[A-Za-z_]+\.[0-9]+)*$` in each ELF's symbol table;
  - (c) the same instruction count, every word equal raw except data-address words, which must give the same masked word and the same symbol+offset through each ELF's symbol table;
  - (d) the same entry modulo 64;
  - (e) no branch of any kind from another function to the entry;
  - (f) `fb_on_line`'s source text equal to `a2b1e900`'s.
- **The selftest** (`--selftest-identity`) passes the base and fails nine mutants: one register; the entry moved by 8; a `bl` and a `b` to the entry from another function; the clones `.isra.0` and `.cold.0`; the data pair re-pointed to another `.bss` symbol and at +4; one added instruction.
- **Pass rule:** (a)-(f) hold; a failure returns the release to Gate 1. Gate 3 runs it as soon as the switch is coded (N-3).

The evidence for this form: `releases/R0564_Disk_Menu/docs/gate3/tid/identity_selftest.txt` and `identity_verdict_S3.txt` (PASS: 128 instructions, 4 data-address words resolving to `g_xrgb_lut+0x0` in both builds, entry `0x809d0` in both).

### 10.3 The structure checks, each amended where it lives or stated as still holding

| check | action |
|---|---|
| `tests/check_input_boundary.sh` (2), `:117-129` | amended (3.4) |
| `tests/check_pointing_integration.sh` (4), `:122-125` | **still holds, unchanged**: the call `am_input_bridge_init(&g_bridge, sink_event, sink_reset, sink_pointing, sink_host, ...)` keeps the checked prefix (G1-3) |
| `tests/check_component_observation.sh` | rows amended: `%GROUP_PORT` (two names), `%GROUP_DRV` (`sink_host`, `kbd_input_disk_menu`), R3's object list `:923` (`g_disk_menu`), row (13) (`ks_menu_step` after the gesture's block, `g_df0_drive`'s writers); **a new row** for the menu unit (5.6); R8's set (`ADR-0068:856`) unchanged and re-run |
| `tests/check_audio_lazy_structure.sh` (d), `:290-304`, and its "53 rows" literal in the `expect` label (`:356`) | every new `memset`/`memcpy` (the filter's clears of `owned`, **`am_input_port_release_held`'s clear of `out_codes`, any `memcpy` in `am_disk_select_sort`'s swap**, `am_disk_menu_init`, `am_fb_panel_show`'s clears, the render's bulk fills if written as `memset`) added with its disposition `Z` or `O`; the row count in the label (53) is updated with the list (N-12) |
| `tests/check_board_hash.sh` (7), `:253` | **amended (section 12, finding F-1)**: its `awk` matches the literal line `static void ks_disk_swap(am_machine_t *m, const char *name)`; the return type change breaks it, so the pattern becomes `static am_dm_outcome_t ks_disk_swap(...)` |
| `tests/check_board_hash.sh` (12), `:333-362` | **still holds, unchanged**: `fb_on_line`'s first statement is the tap, and `fb_on_line` is not edited |
| `tools/check_rpi4_boot_image.sh`, `:448` | **amended (F-1)**: `awk '/^static void ks_disk_swap/,/^}/'` becomes `/^static am_dm_outcome_t ks_disk_swap/`; the script is run on every new image |
| `releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh:16`, its mutants `mutate_swap_driver.sh:80`, `mutate_swap_observation.sh:141-161` | **amended (F-1, C-7)**: the extraction pattern `^static void ks_disk_swap\(` becomes `^static am_dm_outcome_t ks_disk_swap\(`; **the extractor also emits the `g_df0_drive` definition line** (as it emits `g_ks_card`, `extract_swap_driver.sh:21-22`), because the extracted `ks_swap_boundary` writes it; mutants that delete a bare `return;` in `ks_disk_swap` (`:161`, S29) need the new `return <outcome>;` text (an API-shape change, the one kind of edit an older test file may take) |
| the three harnesses that compile the extracted text: `test_swap_seq.c` (`CMakeLists.txt:2419-2432`, the `#include SWAP_DRIVER_INC` at `:172`), `test_swap_diff.c` (`:299`), `rom_crossing.c` (`:128`) | **amended (C-7)**: each `#include`s `am_disk_outcome.h` (4.5) before the driver text (its include path already holds `src/hal/rpi4`, `CMakeLists.txt:2423-2424` for `test_swap_seq`; the other two likewise); `test_swap_seq.c:191`'s call `ks_disk_swap(&g_machine, want)` still compiles (the value is discarded) |
| `releases/R0529_Disk_Swap_Amiga_Time/tests/host/mutate_swap_observation.sh:150` (S20) | **amended (C-7)**: its perl pattern matches the gesture block's literal text `ks_disk_swap\(&g_machine, want\);\n#endif`; updated to the two statements of 4.5 |
| `tests/check_board_hash.sh` (7), `:252-254` | **checked (C-7)**: the hash branch of `ks_field` must contain no `ks_disk_swap(`; the restore function is named `ks_dm_apply` for that reason |
| `tests/check_display_window_spelling.sh` | the panel's constants are new and spelled once (A3.D10): re-run, amended if it counts the header's definitions |
| `tests/check_flip_log_grammar.sh`, `check_cores_log_grammar.sh`, `check_input_integration.sh:168` | re-run against a capture that has the new status fields and `[R0564]` lines; amended only if a grammar rejects them |
| `tools/check_rpi4_boot_image.sh` | run on every new image |
| T-ID's scripts | `releases/R0564_Disk_Menu/tests/host/check_fb_on_line_identity.sh` (`--identity`, `--selftest-identity`) and `tid_identity.py`; `tid_compare.py` and the script's loop mode are kept only as the record of the ratified form's failure; registered in ctest with the R0564 tests (the identity selftest in `verify`; the identity comparison by name, since it needs the two board ELFs, as R0559's image checks do) |
| **`tests/check_component_observation.sh` R16 (g), a new rule (iii)** (C-5; ADR-0086 A1 Amends 23c) | (iii) in `am_fb_rpi4.c`, the only assignment to a sink's `on_line` member through `panel_sink` is in `am_fb_rpi4_panel_latch`, and its value is `panel_line_open` or `panel_line_closed`; no assignment to `panel_sink->on_frame` or `panel_sink->ctx` anywhere; `panel_line_open`, `panel_line_closed`, `panel_base` and `panel_sink` assigned only in `am_fb_rpi4_panel_attach`; and R16 (g) (ii)'s rules unchanged. **Mutation-tested like R16's others**, each mutant must fail: a write of `panel_sink->on_frame`; a second writer of `->on_line` (in `fb_on_line_panel`); a third value written (`panel_sink->on_line = fb_on_line`); `panel_sink` assigned outside the attach |
| R0559's `tests/target/check_audio_loop_split.sh` (ctest `r0559_audio_loop_split`, `CMakeLists.txt:4067`) | **re-run on every R0564 image**: the guard of Context 7's class for the audio loop |
| `releases/R0564_Disk_Menu/tests/host/image_compare.py` | **evidence, not a gate**: re-run on the images of the sitting, the output committed beside the run sheet (A1.8's boot 2 failure rule uses it) |

---

## 11. The board sitting (outline only; the run sheet, in Italian, is Gate 3's)

Francesco's steps; every kernel from one commit, in `/home/francesco/aminds-target-images/`. Q17 (a) merges the ADR's boots 1 and 3, so the boots are numbered 0, 1, 2, 4, 5.

| boot | kernel | what it shows |
|---|---|---|
| **0** | none first: **Q18 (a): he saves the RP2040's flash** (BOOTSEL; `picotool save -a -v <file>`, the tool and the exact command cited by Gate 3 from its own `help save`, ADR D8.5), records the sha256; **then** reflashes R0564's `aminds_kbd.uf2` and boots `kernel8-r0559-shipped.img` | keyboard, mouse, joystick as before; each F12 press: `kbd_bad_frame` +1 (rarely +2) and `kbd_seq_gaps` +1, held keys released, nothing else; failure rule: ADR boot 0 |
| **1** | `kernel8-r0564-h.img` (hash image, menu present) on *Workbench 1.3* | the first 3,000 fields with the menu never opened (the `[R0564] menu opened at field <f>` line shows the field of the first open), then the Shell as Q16 (a) decides, type, F12 with a letter held, type while open, Return to show `this image keeps its diskette`, Esc; `board_compare` PASS over the whole capture; `dm_orphan` 0 **in a capture with no SEQ gap (`kbd_seq_gaps` unchanged by the menu's use) and no refusal (`in_refused` 0)** (D2.10; N-10: after a gap the physical BREAK of a code the recovery already released raises `orphan` without a menu fault); the capture undamaged, so the menu is used before three minutes (R-UART-RX-DAMAGE) |
| **2** | `kernel8-r0564-f.img` on *Spooky Town* | revision 3: see "Boots 2 and 4, revision 3" below the table |
| **4** | `kernel8-r0564-p.img` (core-0 probe) on *Spooky Town* | revision 3: see "Boots 2 and 4, revision 3" below the table |
| **5** | `kernel8-r0564-f.img` on *Eon* (disk A in the drive, disk B in the catalogue) | at the disk-2 icon: F12, choose disk B, Return; eject, 100 empty fields, insert; the "EON" end title |

**Boots 2 and 4, revision 3** (ADR-0086 A1.8, Question A1-2 answered (a): rule L with the menu open too):

- **Boot 2**, `kernel8-r0564-f.img`, *Spooky Town*, menu never opened.
  - **What it shows:** `fb_on_line` is the shipped one (T-ID); the rest of core 0's code is not (A1 Context 7). Rule L in every window and `throttled` 0, against F1's worst of -2,546 us.
  - **The failure rule (C-4):** a window below -5,000 us with the menu closed, T-ID having passed, puts the cost outside `fb_on_line`, in the code generation of unedited functions. Back to Gate 1 with `image_compare.py` re-made for the sat image.
- **Boot 4**, `kernel8-r0564-p.img`, *Spooky Town*, menu opened through t = 30-45, moved, closed.
  - **What it shows:**
    - `C0P_DRAW` with the menu open against closed (one bracket a line in both): the added copy, computed +3,980..4,389 cycles a covered line with LACE clear;
    - rule L in every window with the menu open, including the open's and the first change's fields (computed 680..750 us);
    - his approval of the glyphs, in his words.
  - **The failure rule:** as Question A1-2 decides. Under (a), a rule-L failure with the menu open returns to Gate 1, where F is the recorded alternative.

---

## 12. Open items, and what the ADR leaves out or has wrong

### 12.1 Left to Gate 3 or earlier (not decided here)

1. **The palette's four values and their RKM citation** (section 8): needed **before Gate 3 writes `am_fb_rpi4.h`**; if no manual text carries them, his decision on the fall-back.
2. **Q16 (a): Intuition's keyboard control of the pointer** (revision 2, N-4: its V34 question gets **the same host-observation fall-back as section 8, pending the same decision of his**: Workbench 1.3 booted on the host model, Amiga + cursor-key events sent, the pointer position read before and after; it is a validated observation, not a citation, so it needs his word that this class of evidence stands). The main session's source record `releases/R0564_Disk_Menu/docs/sources/intuition_keyboard_pointer.txt` quotes ADCD 2.1 (`Libraries_Manual_guide/node01F0`: Amiga key + cursor keys move the pointer; Left Alt + an Amiga key = left button), but its section 5-6 states that the text carries no version qualifier and **does not settle that Kickstart 1.3 (V34) has the feature**. Per Q16 (a)'s own last sentence ("If no source is found, (b) applies"), whether (a) stands for 1.3 is open until a 1.3-era source or his word. **Decided 2026-11-17 by his "A": the host observation stands as the source; if the pointer does not move on the host, Q16 (b) applies.**
3. **Q18 (a): a `picotool` built with USB support**, its `help save` and the way back onto the device (UF2 through BOOTSEL, or `picotool load`) cited by Gate 3 before the run sheet (ADR D8.5; the picotool built for the SDK has no `save`).
4. **The glyph drawing** (D5.3): drafted at Gate 3, approved by him at boot 4; the comparison run and its output committed.
5. **R-DM-FWHASH**: both hashes recorded, the search for `b7de1f53...`, the saved flash compared with the rebuild.
6. The shipped `kernel8-r0559-shipped.img` stays in the delivery directory through the sitting (ADR D8.2, R2-7 (a)).
7. The exact build flags of the base and ON images for T-ID come from R0559's and R0562's freeze records (10.1).
8. Amends rows 1-29: the annotations are applied inline at the ratification's date by the main session ("applied at ratification" in the ADR); this spec does not write them.
9. The Italian run sheet and the per-boot log names (ADR table).
10. **R-DM-STOPFRAME, one more clause (N-7):** in the not-started, calibrated-vsync fallback the deferred flip of the `Inserting` unit may not happen before the load's stop (`vs_poll` runs from `ks_drain` and the paced loop, `main.c:1556`, `:2700`, not from `hal_wait_cb`, `:399-403`), so D7.3's "never early" does not hold there; a fallback only.
11. **R-DM-COST, restated by A1.8:** the menu-open cost is an added copy, computed +340..375 us a field with LACE clear (+170..187 under LACE), and 680..750 us in the open's and the first change's fields. Boot 4 reads it.
12. **R-DM-SINGLEBUF, restated by A1.9:** on a single-buffered grant each covered row holds Denise's pixels between the base's stores and the copy, every field; scan-out can show them as a speckle inside the panel. Flip images are unaffected.

### 12.2 Found by this spec; the ADR is not changed here

| # | finding | where | consequence |
|---|---|---|---|
| **F-1** | The ADR's list of structure checks to amend (Consequences, `:320-327`) does **not** include the scripts that match the literal text `static void ks_disk_swap(`, which the outcome return type changes: `tests/check_board_hash.sh:253` (its (7)), `tools/check_rpi4_boot_image.sh:448`, R0529's `extract_swap_driver.sh:16` and its mutants (`mutate_swap_driver.sh:80`, `mutate_swap_observation.sh:141`, `:161`). | `grep -rn 'ks_disk_swap' tests tools releases/R05*` | they are amended in the commit that changes the signature (10.3); T-SWAP's extractor depends on it. Not a design change |
| **F-2** | D4.1 says "one added per-line test - false whenever the latched word says hidden". With a zero-initialised struct meaning hidden (needed so every hand-built struct of an earlier release's test keeps its meaning), a plain `latched_top` word cannot be 0 for hidden and give one compare; the spec uses an xor-encoded word (6.2). Consistent with the ADR; recorded because the ADR's sentence suggests a boolean | ADR `:140` | none |
| **F-3** | **No source for Workbench 1.3's palette found** (section 8). Q11 (a) says the values are cited from the RKM at Gate 1; Gate 1 cannot cite what it cannot read. The ratification was given on that sentence | ADR `:156`, `:420` | the ADR's own fall-back for a missing source is not stated; section 8 proposes one and leaves the decision to him |
| **F-4** | D7.2's table gives, for `REFUSED_PENDING`, the status-row text `DF0: empty - <name> is being inserted`, which is also the drive row's text (D3.3) in the same state: the panel would show the same sentence twice | ADR `:187`, `:125` | the spec follows the ADR's text exactly (6.1); if he finds the repeat odd at boot 4, a one-string change |
| **F-5** | D6.5 covers only the list row's name fitting; the drive row (`DF0: empty - <name> is being inserted` is 5 + 8 + 63 + 18 = 94 cells at a 63-character name) and the status row (`eject refused: <name> stays in`, 87) can exceed 80 cells | ADR `:172` | the spec adds the cut rule (6.1): the name is cut with the substitute glyph as its last cell |
| **F-6** | D3.4 says `ks_field` "reads the request word ... through **one** function" at its take and at its render, but D7.1's take is deferred (a request is first *seen* and later *taken*). One function that both reads and takes would take at first sight | ADR `:130-131`, `:176-179` | the spec's one cross-group function is `am_disk_menu_drv_poll(m, out, take)` with a `take` flag (4.4); the read at first sight is `take = 0`, the take is `take = 1` |
| **F-7** | The filter "prints the field of its first open" (D2.10, boot 1). The menu unit has no UART (the new row's R1) and the filter is in the host group, which may not print | ADR `:119`, `:357` | the print is made by `ks_menu_step` when the poll first shows an open menu (4.5 step 6) |
| **F-9** | `[R0564] catalogue n: <name>` leaves `n` undefined | ADR `:171` | G1-8: 1-based |

Nothing found contradicts a ratified decision. The ADR needs no redesign for any of F-1 to F-7 or F-9. (F-8, "the ADR's status line still reads PROPOSED", is withdrawn: `git show 1f2ce421:docs/adr/0086-disk-menu.md` line 3 already reads RATIFIED, N-2; the numbering F-9 is kept.)

---

## 13. Revision log (revision 2, 2026-11-17)

One line per condition or note of `releases/R0564_Disk_Menu/docs/gate2_spec_review.txt`: what changed and where. Every cited file was read before the text was changed.

| item | disposition | what changed, where |
|---|---|---|
| **C-1** | applied | 4.4 adds `am_disk_menu_drv_answered`; 5.5 `am_dm_row_text` takes `answered` and it overrides `hv.status` (blank for `ARMED`/`SAME`); 6.6 sets `mark_seq` only when the effective status is `INSERTING`; T-MENU, T-SWAP gain the no-`Inserting`-at-first-sight cases |
| **C-2** | applied | 4.5 opens with the exact unconditional set (`am_disk_outcome.h`, `g_df0_drive`, the outcome return, `prev`, `ks_dm_apply`) against the option-only set; the gesture block is written out (`o = ks_disk_swap(...); ks_dm_apply(prev, o)`; hash branch `ks_dm_apply(prev, REFUSED_HASH)`); 4.3 and 4.5 move both enums to `src/hal/rpi4/am_disk_outcome.h` |
| **C-3** | applied | 4.5 "`prev` and how it is restored": `prev = kbd_input_disk_select()->current`, restored by `am_disk_select_set_current(s, s->name[prev])`; `count`/`name[i]` read as members; no new accessor; 6.6 names the callback's reads |
| **C-4** | applied | 4.5: hash form (`busy = 0`, `SAME` first, else `REFUSED_HASH`, no bound); the bound counts `g_dm_fields` (once per `ks_menu_step`) in every image, not `am_disk_swap_fields`; T-SWAP case |
| **C-5** | applied | (a) 5.2 open and 5.3: Return posts nothing while `(req>>16) != (out>>16)`, status `Inserting` on reopen; (b) 4.5 step 2: a pending request seen with `state == CLOSED` is taken at first sight, `dm_take_late` not counted; T-MENU, T-SWAP cases |
| **C-6** | applied | 5.2 closed bullet: a DEV_STATUS detach clears its class's wire word in every state; T-FILTER closed-state case and a mutant |
| **C-7** | applied | 10.3: the three R0529 harnesses include `am_disk_outcome.h`; the extractor also emits the `g_df0_drive` line; S20's pattern updated; `ks_dm_apply` named for check (7); 2.1: `AM_HOST_NONE` moved to `am_hid_report.h` so `test_am_hid_report`'s include path is unchanged |
| **C-8** | applied (factoring chosen) | 4.5 "The boot, factored": `ks_catalogue_boot()` and `ks_catalogue_boot_drive(found)` extracted by T-SWAP, plus a row (13) clause pinning the order in `ks_storage_load` and the writers of `g_df0_drive`; T-CAT states which tests reach which fact |
| **C-9** | applied | T-PANEL pins the base `am_fb_rpi4.{c,h}` by sha256 and blob (a2b1e900) and builds it beside the new file; T-ID: tail call written in the source (6.2), the permitted delta listed exactly, a frame record is a failure, exactly one `fb_on_line*` symbol |
| **C-10** | applied | 5.6 names `am_disk_menu_counters` as the one diagnostic read; 4.5 step 6 names the tokens `dm_opens dm_withheld dm_released dm_dropped dm_orphan dm_take_late` after `kbd_host_reserved`, under the option |
| **C-11** | applied | 6.2 spells `AM_FB_PANEL_COLS/CELL_W/W/ROWS` once; `am_fb_panel_t` declared in `am_fb_rpi4.h` (6.4); the menu header's grid tied by one `_Static_assert` in `main.c` |
| **C-12** | applied (correction chosen) | 6.4: the latch is restructured to one writer per word, `fits` computed at attach; the exact writes are stated and a dated correction of ADR-0084's description (`0084-flip-core.md:311`) and `ks_cut`'s comment is recorded for Gate 3 |
| **C-13** | applied | 3.4: one definition per sink, the filter call inside `#ifdef`; check (2)'s expectation stated as the raw-text call set |
| **C-14** | decided 2026-11-17, his "A": the host observation (fall-back 2) for the palette and for Q16 | section 8: one paragraph says so; its broken sentence in item 1 repaired; the search not widened (per the coordinator) |
| **C-15** | applied | 3.1 s6 bullet adds `AM_PKT_HOST_MENU 0x10u` to the codec copy |
| **N-1** | no action | the reviewer's confirmation |
| **N-2** | applied | F-8 dropped (12.2); the ADR reads RATIFIED at `1f2ce421` |
| **N-3** | applied | G1-2's reason corrected (`am_hid_report_init` sets three fields; the choice stands on one call site against three) |
| **N-4** | applied | 12.1 item 2: Q16's V34 question gets the section 8 host-observation fall-back, pending the same decision |
| **N-5** | no action | confirmed by the reviewer |
| **N-6** | applied | 5.2 "While open": the Caps Lock test precedes the `owned` update; a T-FILTER mutant |
| **N-7** | applied | 6.4 and 12.1 item 10: the "never early" exception on the not-started calibrated-vsync fallback, under R-DM-STOPFRAME |
| **N-8** | applied | 5.5: the first render after an open draws `view.place` while `awaiting`; `am_dm_hostview_t.awaiting`; T-MENU case |
| **N-9** | applied | 5.3: `host_step`'s closed path is one load and one compare; boot 2 measures it |
| **N-10** | applied | 5.2 and boot 1: `dm_orphan` 0 only with no SEQ gap and no refusal |
| **N-11** | applied | 6.4: every `am_fb_panel_t` member tagged `[render]`, `[latch]` or `[wiring]`; sequence numbers replace the two doubly-written flags |
| **N-12** | applied | 10.3: `out_codes` clear, a sort `memcpy`, and the "53 rows" literal |
| **N-13** | applied | section 7: the tie-break never fires; harmless |
| **N-14** | applied | section 7: the underscore in row 6, judged at boot 4 |


## 13b. Revision log (revision 3, 2026-11-18)

| item | disposition | what changed, where |
|---|---|---|
| T-ID FAIL (Gate 3, `c04efd0b`) | ADR-0086 A1 (his "S") | 6.2 replaced; 6.4; 9; 10.2 T-PANEL, T-HASH, T-ID; 10.3; 11 boots 2 and 4; 12.1 items 11-12 |
| delta revision 2 | the blind Gate 2 of A1 | C-1, C-2 (10.2 T-ID: the identity form, the instrument and its nine mutants); C-4 (11 boot 2); C-5 (10.3 R16 (g) (iii) and its four mutants; 6.4 "the `on_line` member only"); C-8 (10.2 T-PANEL: the buffer, the count); C-9 (G1-13, 6.2: four members); C-10 (12.1 item 12); N-2 (6.2 placement), N-3 (10.2 T-ID), N-4 (6.2's `fb == NULL`), N-6 (9) |

## 14. Gate 3's findings resolved (revision 3)

Gate 3 (`releases/R0564_Disk_Menu/docs/gate3/gate3_record.md` section 4) met ten places where revision 2 was silent or said two things. Each is resolved here; the choice binds Gate 3.

| # | finding | choice | reason |
|---|---|---|---|
| 1 | the menu unit needs `AM_PKT_HOST_MENU` (5.1 names it), `AM_PKT_STATUS_ATTACHED` and `AM_PKT_DEV_ATTACHED`/`_SWITCH`, but section 5's include list omits `aminds/am_packet.h` | `am_disk_menu.c` also includes `aminds/am_packet.h`; the new structure-check row (5.6) allows it | the shared contract header carries those names (ADR-0086 D1.7); spelling them again in the menu would be a second source |
| 2 | `am_fb_panel_set_row` "marks the row changed", but 6.4's struct has no member for it | a changed row is set in BOTH stale masks; `am_fb_panel_render` draws `stale[back]` and clears it; no new member | equivalent to 6.5's rule ("draws `changed | stale[back]`, clears `stale[back]`, sets the changed rows in `stale[back ^ 1]`") with one member fewer |
| 3 | 6.6 writes `p->mark_seq++` in `ks_menu_step`, while 6.4 tags `mark_seq` `[render]`, "written only by `am_fb_panel_*`" | the function `am_fb_panel_mark(p)` (6.5) does the increment; `ks_menu_step` calls it | keeps 6.4's one-writer rule literal for the structure check |
| 4 | 5.3 has no row for a new outcome while OPEN (the menu reopened after RESET closed it with a request unanswered) | `seen = out.seq` only, as CLOSED; the menu does not close on `ARMED` there | the menu was not inserting; the status row is right anyway, because `answered` overrides it (5.5) |
| 5 | after a refusal, Esc, then F12, the literal `answered` override (5.5, ADR D3.4) shows the old refusal again | kept literal | ADR D3.4 and 5.5 say it; the row says something true of the last request; his eye judges it at boot 4 (recorded, not changed) |
| 6 | 6.1 spells the rows' strings but not their first cell | every row starts at cell 0 as spelled; the title's leading space is part of its spelling | no rule exists; the spelled strings are the spec's text |
| 7 | 6.1 says the help row is "(60 cells)"; the string as spelled is 59 | the string as spelled, 59 cells; "(60 cells)" corrected | the string is the normative text |
| 8 | the title's `n/N` with an empty catalogue | `0/0` | `n` is `cursor + 1` of an entry; with none there is no entry |
| 9 | 4.5 step 5 prints `[R0564] menu opened at field <f>` without saying which count | `g_dm_fields`, `ks_menu_step`'s own count (once per `ks_field`, every image) | it exists in the hash image, where `am_disk_swap_fields` does not (C-4's reason) |
| 10 | section 9 puts the two sources "beside `am_disk_select.c`" and also "under the option" | `target_sources` under `if(AMINDS_DISK_MENU)` | "under the option" is the binding half; an image without the menu does not carry them |

