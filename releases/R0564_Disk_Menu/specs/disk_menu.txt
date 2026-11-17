# SPEC - R0564 *The Disk Menu* (Gate 1's technical specification)

**Status:** Gate 1, written 2026-11-17, revision 1.
**Model in force:** Sonnet 5.5 (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 1 (the release document records the Opus escalation for Gates 0, 2 and 3, `releases/R0564_Disk_Menu/R0564_Disk_Menu.md:7`; Gate 1 is not escalated). Effort: not observable from this session.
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
| G1-2 | D1.1, `:90` | The firmware's host sink: passed at the feed call or at the report's init | **At the feed call**, as one new trailing parameter `const am_hid_host_sink_t *host` of `am_hid_report_feed` (NULL = none) | `am_hid_report_init` runs at power-on, at a keyboard's mount and at its unmount (`firmware/rp2040/src/main.c:310`, `:353`, `:497`) and clears the struct (`am_hid_report.c:17-29`): a binding kept in `am_hid_report_t` would be erased at three places and re-bound at three, and a missed re-bind loses F12 silently. The feed call already passes the keymap, `on_key` and `ctx` every time (`main.c:387`): one call site, stateless, the NULL default leaves every other caller unchanged | 2.1 |
| G1-3 | D1.4, `:93` | Keep `am_input_bridge_init`'s signature with a five-sink constructor, or change the signature | **Change the signature**: `on_host` is a new parameter between `on_pointing` and `ctx`; no second constructor | a four-sink constructor left in the tree is a path an image can build with the sink silently omitted, the R0470 failure mode that `tests/check_pointing_integration.sh` (4) exists to prevent (`:122-125`); check (4)'s pattern is a prefix and still matches (`am_input_bridge_init(&g_bridge,sink_event,sink_reset,sink_pointing,` followed by `sink_host`), so the check needs no edit; 4 callers are amended (section 3.2) | 3 |
| G1-4 | D2.1, D2.4, `:110`, `:113` | Names of the new functions | `am_input_port_release_held`, `am_input_port_key_down`; `sink_host`; `kbd_input_disk_menu()`; the menu unit's host entries `am_disk_menu_filter_key`, `_filter_pointing`, `_reset`, `_host`, `_host_step`; driver entries `am_disk_menu_drv_*` | verb-noun, port prefix for the port's, unit prefix for the unit's | 3, 4, 5 |
| G1-5 | D5.2, Q11 (a), `:156`, `:420` | The four Workbench 1.3 colours "cited from the RKM at Gate 1" | **No source found: not in the repository, and not in the whole ADCD 2.1 RKM Libraries guide (all 1,559 nodes searched).** The role-to-index table and the code are specified; the four 12-bit values are left as the one unfilled constant `AM_FB_PANEL_RGB12`, to be filled from an RKM citation before Gate 3 starts | see section 8 | 8 |
| G1-6 | D3.3, D7.2 | The language of the panel's strings | **English, ASCII**, the strings exactly as the ADR spells them (`Inserting <name>`, `eject refused: <prev> stays in`, ...); the run sheet is Italian, the panel is not | the ADR gives every string in English; the font covers `0x20..0x7E` only (D5.1); the Amiga's own system text is English | 6 |
| G1-7 | D5.3 | The drawing file's format, the generator, the generated table's shape | `src/hal/rpi4/am_menu_font.txt`; `tools/gen_menu_font.py`; `src/hal/rpi4/am_menu_font.c` and `.h` | section 7 | 7 |
| G1-8 | D6.4 | What `n` is in `[R0564] catalogue n: <name>` | the 1-based entry number, `[R0564] catalogue <i>: <name>`, i = 1..N in sorted order | the panel's position `n/N` is 1-based; one numbering for the capture and the screen | 6.3 |
| G1-9 | D8.1 | The option's default predicate and banner token | default ON iff `AMINDS_KICKSTART_ROM` and not `AMINDS_FLIP_CAL`; banner token ` disk-menu=on`, after ` core0-probe=on`, before the `disk=` token | D8.3 (the hash image carries it), D8.4 (the calibration image has none), boot 4's P image is the shipped image plus the probe, so it needs the menu | 9 |
| G1-10 | D3, D4, D7 | The constants the ADR gives as numbers: page, cells, bound of the wait | spelled once each (sections 5.1, 6.1, 4.1): `AM_DM_PAGE 10u`, `AM_DM_TAKE_BOUND_FIELDS 6u`, `AM_FB_PANEL_*` | A3.D10's rule: constants spelled once | 4-6 |
| G1-11 | Acceptance, T-ID | The operational form of T-ID | the ADR already gives it (`:343-348`); this spec adds the file placement and the invocation (section 10) and one refinement of the per-line test's encoding (section 6.2) so that "one compare, one branch, one call" is literal | | 6, 10 |
| G1-12 | D1.1 | Name of the firmware's host table | `firmware/rp2040/include/am_hostmap.h`, `src/am_hostmap.c`, `am_hostmap_build()` | beside `am_keymap.c`, which has `am_keymap_build()` (`main.c:496`) | 2.1 |

---

## 2. The RP2040 firmware

Placement: `firmware/rp2040/`. Owner group: not applicable (the firmware has no ADR-0068 groups; the host-testable modules are single-threaded, the callbacks run from `tuh_hid_report_received_cb`).

### 2.1 Files, types, signatures

New `include/am_hostmap.h`, `src/am_hostmap.c` (freestanding, no SDK; host-tested):

```c
#include <stdint.h>
#include "aminds/am_packet.h"            /* AM_PKT_HOST_MENU */
#define AM_HOST_NONE   0x00u             /* "no host function" (never sent; ADR-0086 D1.2 keeps 0x00 unassigned) */
#define HID_USAGE_F12  0x45u             /* HID Usage Tables, Keyboard F12; hid.h:435 of the SDK the firmware builds with */
void am_hostmap_build(uint8_t map[256]); /* every entry AM_HOST_NONE, then map[HID_USAGE_F12] = AM_PKT_HOST_MENU */
```

`HID_USAGE_F12` is the value the keymap's own test already treats as the unmapped F12 (`firmware/rp2040/tests/test_am_keymap.c:175`, `map[0x45] == AM_KEY_NONE`) and the SDK names `HID_KEY_F12 0x45` (`/home/francesco/pico/pico-sdk/lib/tinyusb/src/class/hid/hid.h:435`). `am_keymap.c` is **not edited**.

Changed `include/am_hid_report.h` and `src/am_hid_report.c`:

```c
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

`firmware/rp2040/CMakeLists.txt` gains `src/am_hostmap.c` in the `add_executable` list (beside `src/am_keymap.c`). The root `CMakeLists.txt` targets `test_rp2040_firmware` (`:2979`), `test_am_hid_report` and the new T-FW target add `firmware/rp2040/src/am_hostmap.c`.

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
- **s6** (the codec, `:109-127`): the enum gains `AM_PKT_HOST=0x0A` (comment `// R0564`), `am_pkt_valid`'s last line reads `f[2]<=AM_PKT_HOST;   // R0564`.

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

`kbd_input_init` (`:98-104`): `am_input_bridge_init(&g_bridge, sink_event, sink_reset, sink_pointing, sink_host, (void *)0);` and `am_disk_menu_init(&g_disk_menu);`. Under `AMINDS_DISK_MENU` the sinks are as above; without the option (D8.2) `sink_host` is `(void)ctx; (void)fn;` (the counter still counts) and the three sinks are today's bodies; the menu object and its calls are compiled out.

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

`current` in the view is the catalogue's `current` index (the entry in the drive, or the incoming one during ADR-0071's interval; with `FOREIGN` it names nothing in the drive); `place` is where the cursor goes at the first view (`current` when `drive` is `CATALOGUED`, else 0: D3.2); `busy` is `am_disk_swap_busy`. The enum `am_dm_outcome_t` lives in the menu header because both the driver (`main.c`) and the menu name it; `ks_disk_swap` returns it. `AM_DM_OUT_SAME` and `AM_DM_OUT_REFUSED_HASH` are never returned by `ks_disk_swap` (they are `ks_field`'s, D7.1); `AM_DM_OUT_NONE` is returned by no function.

### 4.4 Driver-group functions (called from `ks_field`, bus thread, core 0)

```c
typedef struct { uint8_t state; uint8_t status; uint16_t cursor; uint16_t req_seq; uint16_t req_index_plus1; uint8_t pending; } am_dm_hostview_t;
/* The ONE cross-group read (D3.4): a [driver] function that reads the [host] members req, state, cursor, status.
 * If take != 0 and a request is pending, it also sets `taken` to the request's seq in the same call (no call in between:
 * the decode runs only inside a call, ADR Context 9). */
void am_disk_menu_drv_poll(am_disk_menu_t *m, am_dm_hostview_t *out, int take);
void am_disk_menu_drv_view(am_disk_menu_t *m, const am_dm_view_t *v);      /* writes the view, then view_seq++ (last) */
void am_disk_menu_drv_outcome(am_disk_menu_t *m, uint16_t req_seq, am_dm_outcome_t o);   /* one store */
```

`taken` is written only by `drv_poll(take=1)`; `out` only by `drv_outcome`; the view only by `drv_view`.

### 4.5 `main.c`: the driver step, its words, the render

New in `src/hal/rpi4/main.c`, all under `AMINDS_DISK_MENU` and, for the swap parts, `#ifndef AMINDS_BOARD_HASH`:

| object | owner | writers (D7.6's places only) |
|---|---|---|
| `static uint8_t g_df0_drive` (an `am_dm_drive_t`; `EMPTY` at wiring) | `[driver]`, the bus thread's boundary-time code (ADR-0071 D11) | the boot, after the insert succeeds (`main.c:2046-2055`): `CATALOGUED` if the lookup found the name, `FOREIGN` if not (**the lookup's result, discarded at `main.c:2033`, is kept in a local `found`**); `ks_menu_step` from the outcome (`EMPTY` on `EMPTY_LOAD` and `EMPTY_ARM`, `CATALOGUED` on `ARMED`, others unchanged); `ks_swap_boundary`: `CATALOGUED` on a successful insert (beside `main.c:2903`), `EMPTY` on a refused one (`:2898-2902`) |
| `static uint32_t g_dm_first_field` (0 = no request waiting), `static uint32_t g_dm_take_late` (the counter `dm_take_late`) | `[driver]` | `ks_menu_step` only |

`ks_disk_swap` (`main.c:2780`, `static void`, under `#ifndef AMINDS_BOARD_HASH`) becomes `static am_dm_outcome_t ks_disk_swap(am_machine_t *m, const char *name)`: each `return;` becomes `return <outcome>;` by the table below; the end of the function (after `gov_prime();`) returns `AM_DM_OUT_ARMED`; its body, calls and prints are otherwise unchanged (ADR D9). `ks_field`'s existing call (`main.c:3033`) becomes `(void)ks_disk_swap(&g_machine, want);` and D7.6's rule is applied to the gesture's result as to the menu's (Q15 a, below).

| `return` site (`main.c`) | outcome |
|---|---|
| `:2797-2798` (busy; after the restore) | `AM_DM_OUT_REFUSED_PENDING` |
| `:2809-2813` (eject refused) | `AM_DM_OUT_REFUSED_EJECT` |
| `:2828-2835` (outstanding sectors, reinserted) | `AM_DM_OUT_REFUSED_KEPT` |
| `:2837-2852` (load failed) | `AM_DM_OUT_EMPTY_LOAD` |
| `:2861-2864` (`am_disk_swap_begin` refused) | `AM_DM_OUT_EMPTY_ARM` |
| end of function | `AM_DM_OUT_ARMED` |

**One new static function, `ks_menu_step(am_machine_t *m)`**, holds every driver decision, so that T-SWAP can extract it verbatim as R0529's `extract_swap_driver.sh` extracts the others. `ks_field` gains exactly one call, `ks_menu_step(&g_machine);`, **immediately after the gesture's block** (`main.c:3022-3037`), before `am_disk_io_publish` (`:3049`) and `ks_persist`: the gesture first, its order unchanged (ADR D7.1). In the hash image `ks_menu_step` is compiled and handles `REFUSED_HASH` (no `ks_disk_swap` call).

`ks_menu_step`, in this order, with no call between the poll and the take of one decision:

1. `am_disk_menu_drv_poll(m, &hv, 0)`.
2. If `hv.pending`: if `g_dm_first_field == 0` set it to the field counter (`am_disk_swap_fields(&g_swap)`, plus 1 so it is never 0) and decide on **live facts**, the first time `ks_field` sees the request:
   - requested index equals `current`, drive word `CATALOGUED`, and `am_disk_swap_busy` false: `SAME`: `drv_poll(take=1)`, `drv_outcome(seq, SAME)`; clear `g_dm_first_field`.
   - hash image: `REFUSED_HASH`: print ADR-0070 D1's line (today's text, `main.c:3025-3031`, naming the requested entry), take, outcome, restore `current` to `prev`.
   - `am_disk_swap_busy` true: take at once; `ks_disk_swap` refuses (`REFUSED_PENDING`) and D6's restore stands.
   - otherwise: render the `Inserting` row (6) and wait.
3. If a request waits: take it when a frame carrying the row has been published (`am_fb_panel_row_published`, section 6.6) **or** at the 6th field after first sight (`field - first >= AM_DM_TAKE_BOUND_FIELDS`, counting `dm_take_late` when the bound, not the publication, took it). At the take the same tests of step 2 are made again on that field's facts (a gesture taken earlier in the field can have armed a swap or moved `current`). `prev` = `current` before the take; for a menu take `am_disk_select_set_current(kbd_input_disk_select(), name)` by the requested entry's name; call `ks_disk_swap(m, name)`.
4. Apply D7.6's rule to the outcome: `REFUSED_EJECT`, `REFUSED_KEPT`, `REFUSED_HASH` restore `current` to `prev`; `REFUSED_PENDING` keeps D6's restore; `ARMED`, `EMPTY_LOAD`, `EMPTY_ARM` keep the incoming. Set `g_df0_drive` (table above). **The same rule runs for the gesture** (Q15 a): `ks_field`'s gesture block saves `prev` before `am_disk_select_take` advances `current`, and calls the shared rule with the result of `ks_disk_swap` (or `REFUSED_HASH` in the hash image).
5. Write the view (`drv_view`), then the outcome if there is one (`drv_outcome`), then render (6.5). The view is written every field in which the menu is not closed; a closed menu costs the poll only.
6. Prints (UART, core 0, ADR D7.2: the swap's prints are today's): `[R0564] menu opened at field <f>` when the poll first shows `state != CLOSED` after a closed field, `[R0564] menu closed at field <f>` on the reverse (the host group has no UART, R1 of the new check row); the status-line fields of D2.10 and `dm_take_late` printed once a status interval beside the keyboard group.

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

- **Closed:** every key event passes except a BREAK whose code is owned (dropped, bit cleared, `dropped++`). A MAKE clears its code's `owned` bit and passes. A keyboard STATUS ATTACHED clears the whole of `owned` in every state, before the state is tested, and passes (`filter_proto.c:124-128`). Pointing events pass; BTN and SW update `btn_wire` and `sw_wire`.
- **Open (F12 while closed):** `state = OPEN`, `awaiting_view = 1`, `view_seq_at_open = view.view_seq`, `status = NONE`, `caps_pending = none`, `opens++`. `am_input_port_release_held(port, 0x62, attempted)`; every code in `attempted` becomes owned and `released += n` (a refused BREAK included: the recovery delivers it and the later physical BREAK is dropped as owned). If `btn_wire` is non-zero push BTN 0; if `sw_wire` is non-zero push SW 0.
- **While open:** no key event reaches the queue (`withheld++`). A MAKE sets `owned[code]` and goes to the menu's key handler (5.4); a BREAK clears it; a Caps Lock edge (`0x62`) only records `caps_pending`. DX and DY are dropped; BTN and SW update the wire words and are dropped; DEV_STATUS passes, and a detach (bit 0 clear) also clears the class's wire word (bit 1 clear: BTN; set: SW). Keyboard STATUS passes (ATTACHED clears `owned`).
- **Close (F12, Esc, outcome `ARMED` or `SAME` of a Return, RESET):** `state = CLOSED`; if `caps_pending` differs from `am_input_port_key_down(port, 0x62)` push the Caps edge; push BTN and SW with the wire words if non-zero (states, not edges). Keys still physically held stay owned; their BREAKs are dropped later. **Rule: a release of a key the guest never saw pressed is dropped.**
- `orphan` counts a BREAK the filter forwards for a code with `am_input_port_key_down` false (expected 0 with the menu used, no SEQ gap and no refusal).

### 5.3 The state machine

| state | event | action |
|---|---|---|
| CLOSED | host MENU | open (5.2) |
| OPEN, `awaiting_view` | any key except F12, Esc, RESET | ignored (withheld, owned) |
| OPEN, `awaiting_view` | `host_step`/key handler finds `view.view_seq != view_seq_at_open` | `cursor = view.place` (clamped to `count - 1`; 0 if `count == 0`), `awaiting_view = 0` |
| OPEN | Up / Down | `cursor` moves by one, wrapping at the ends |
| OPEN | Left / Right | page back / forward: `cursor` moves by `AM_DM_PAGE`, keeping its row in the page, clamped to the last entry; wrapping from the last page to the first and back |
| OPEN | Return, `view.count == 0` | `status = NOCAT` |
| OPEN | Return, `count > 0` | `req = (next seq, cursor + 1)` in one store; `state = INSERTING`; `status = INSERTING` |
| OPEN | Esc, F12 | close |
| INSERTING | any key but RESET (F12, Esc included), before and after the take | ignored |
| INSERTING | RESET | close (the filter's pushes), then the RESET; the request stays posted; its outcome is later only consumed (`seen`) by a closed menu |
| INSERTING | `host_step` finds `out.seq == req.seq` and `out.seq != seen`, outcome `ARMED` or `SAME` | `seen = out.seq`, close |
| INSERTING | same, any refusal | `seen = out.seq`, `state = OPEN`, `status = ` the refusal's status value, the cursor stays on the entry asked for |
| CLOSED | `host_step` finds a new outcome | `seen = out.seq` only |

`host_step` runs once at the end of `kbd_input_poll`; it also resolves `awaiting_view` (so a view written in the field is seen without a key). The first key after the view is decoded against the placed cursor.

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
 * v: the view, n: the catalogue's names as the driver reads them. Pure: no state. */
unsigned am_dm_row_text(const am_dm_hostview_t *hv, const am_dm_view_t *v, const am_dm_names_t *n, unsigned row, char out[80]);
```

The names come only through `n->entry`, which the driver implements over `am_disk_select_t`; the unit never includes `am_disk_select.h`. The `[pure]` functions read no member of `am_disk_menu_t`.

### 5.6 The new structure-check row (ADR D3.4, Amends 10a)

`tests/check_component_observation.sh` gains a row for the menu unit, modelled on `am_disk_swap`'s (`:2397-2434`): R1 (no `am_disk_swap_`, `am_disk_io_`, `am_disk_select_`, `am_storage_`, UART or board identifier; `am_input_port_` is allowed); R2; R3 (no file-scope non-const state); R4 (every member exactly one tag, `[host]` or `[driver]`, the sets of section 4.2 pinned; every function in a group, `[host]`, `[driver]`, `[pure]` or wiring; a group writes only its own tag's members; the cross-group reads exactly one: `am_disk_menu_drv_poll` reads the four `[host]` members it names; the host group reads the view and `out` and no other `[driver]` member); R6; R7. The `kbd_input.c` row and `main.c`'s disk-path row (13) are amended as ADR D2.1 and D3.4 say (row (13): `ks_field`'s order gains `ks_menu_step` right after the gesture's block, inside "the swap request"; `g_df0_drive`'s writers pinned to section 4.5's places; `ks_disk_swap`'s call order, R10 (h), unchanged).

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
| 15 | help: `Up/Down move  Left/Right page  Return insert  Esc/F12 close` (60 cells) | TEXT |

**The drive row**, by the drive word (ADR D3.3): `CATALOGUED` and not busy: `DF0: <name>`; busy: `DF0: empty - <name> is being inserted` (name = the incoming entry, `view.current`); `FOREIGN`: `DF0: <power-on name> (not in the catalogue)` (the name is `n->foreign`); `EMPTY`: `DF0: empty`.

**The status row** (ADR D3.3, D7.2; `<drive name>` is the name the drive row shows):

| `status` | text |
|---|---|
| `NONE` | blank |
| `NOCAT` | `no diskette in /aminds/disks` |
| `INSERTING` | `Inserting <name of cursor entry>` |
| `REFUSED_PENDING` | `DF0: empty - <incoming> is being inserted` (the ADR's text; `<incoming>` = `view.current`) |
| `REFUSED_EJECT` | `eject refused: <drive name> stays in` |
| `REFUSED_KEPT` | `kept: not saved to the card` |
| `EMPTY_LOAD` | `load failed: DF0 is empty` |
| `EMPTY_ARM` | `swap refused: DF0 is empty` |
| `REFUSED_HASH` | `this image keeps its diskette` |

The panel never shows emulator state (Q1 a): no field count, ratio, temperature, version or image name.

**A name too wide for its row** (the drive row and the status row add words around a name of up to 63 characters; ADR D6.5 covers the list row only): the name is cut so that the whole row is 80 cells, its last shown cell replaced by the substitute glyph (a hollow box, D5.1); the catalogue keeps the whole name. A list-row name never needs the cut (2 + 63 <= 80).

### 6.2 `am_fb_rpi4.{c,h}`: constants, state, the per-line test, the variants

Constants (spelled once, `am_fb_rpi4.h`, A3.D10's rule; all `u`):

```c
#define AM_FB_PANEL_W        640u   /* 80 cells x 8 */
#define AM_FB_PANEL_H        256u   /* 16 text rows x 16 framebuffer rows */
#define AM_FB_PANEL_TOP      128u   /* framebuffer row of the panel's first row: machine line 44 + 64 = 108 */
#define AM_FB_PANEL_IDX_H    128u   /* index rows (each stored once, drawn on two framebuffer rows) */
#define AM_FB_PANEL_BYTES    (AM_FB_PANEL_W * AM_FB_PANEL_IDX_H)   /* 81,920 */
#define AM_FB_PANEL_ROWS     16u    /* text rows */
#define AM_FB_PANEL_ROWPX    8u     /* index rows per text row */
```

The panel's first column is `px0 = (am_fb_rpi4_pres_cols(fb) - AM_FB_PANEL_W) / 2`: 16 at 672 wide (margin 16), 0 at the 640 fallback (ADR D4.4; `am_fb_rpi4.h:243` `pres_cols`). `px1 = px0 + 640`.

State: new members **at the end** of `am_fb_rpi4_t` (after `geom_wide_nbuf`, `am_fb_rpi4.h:225`), outside every `#ifdef`, so that no existing offset moves and a hand-built zero struct means "no panel" (the R0550 rule for `margin_periods`):

```c
struct am_fb_panel *panel;      /* NULL: no panel attached; set once at wiring */
uint32_t panel_top_x;           /* LATCHED. 0 = hidden. Shown: AM_FB_PANEL_TOP ^ 0x80000000u. Written by the latch only. */
uint32_t panel_buf;             /* LATCHED buffer index (0 or 1). Written by the latch only. */
```

The per-line test, one added statement in `fb_on_line` **after** `row = (volatile uint8_t *)fb->base + back_off + top * pitch` (`am_fb_rpi4.c:1005`) and **before** `if (woven)`, and after the frame hash (`:908`, still the function's first statement):

```c
if ((top - (fb->panel_top_x ^ 0x80000000u)) < AM_FB_PANEL_H) {   /* one compare, one branch */
    fb_panel_line(fb, row, top, n, cols, first, line->colour);    /* noinline; writes the row(s) completely, incl. the tail */
    return;
}
```

Why the xor: with `panel_top_x` = 0 (hidden, and every hand-built struct) the subtrahend is `0x80000000`, and `top - 0x80000000` is at least `0x80000000 - 511` for `top <= 511`, never below 256; shown, it is `top - 128`, below 256 exactly for `top` in 128..383. So the test is a single unsigned compare with no second condition and no per-pixel predicate (ADR D4.1, A2's rule).

`fb_panel_line` is `static __attribute__((noinline))` in `am_fb_rpi4.c`. It holds **the two variants** (woven: one row; doubled: two rows). For its row or rows, index row `ir = (top - AM_FB_PANEL_TOP) >> 1` in both (rows are doubled in storage; under LACE each field draws its parity's rows from the same index row), `src = panel->buf[fb->panel_buf] + ir * 640`:

1. Denise's columns `[0, min(n, px0))` through `g_xrgb_lut[line->colour[x + first] & 0x0FFF]`, as today;
2. black over `[min(n, px0), px0)`;
3. the panel over `[px0, px1)`: `v = fb->panel->pal[src[x - px0]]`, whatever `n` is (a short line does not shorten the panel), stored to both rows in the doubled variant;
4. Denise's columns `[px1, n)` when `n > px1`;
5. black over `[max(n, px1), min(cols, width))`, as today's tail.

`fb_on_line`'s two existing store loops, their tails and the `return` inside the woven body are **left as they are**; T-ID compares them (section 10). The panel is not drawn by the two R-PO replica sinks in `main.c` (A3.D10; D4.1).

The latch (`ks_cut`, `gov_present_gated`) is 6.4; the render, 6.5.

### 6.3 `am_disk_select.{c,h}`: the bound, the sort, the prints

- `AM_DISK_SELECT_MAX` becomes `256u` (the header's comment gives D6.1's reason). `AM_DISK_SELECT_NAME` stays 64u. `am_disk_select_t` grows to about 16.4 KB (it is the file-scope `g_disk_select`, `kbd_input.c:54`, in .bss).
- `void am_disk_select_sort(am_disk_select_t *s)`: an in-place **insertion sort** by `strcasecmp`-style ASCII order (bytes compared as unsigned; only `A-Z` folded to `a-z`; no locale), ties broken by byte-exact comparison so the order is total and stable; leaves `current` at 0 and `pending` untouched. **It is a separate function, not folded into `am_disk_select_add`**, so R0479's tests, which add names and expect directory order (`releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c`), are unchanged. At most 32,640 comparisons at 256 entries (ADR D6.4, computed).
- `int am_disk_select_refusal(const am_disk_select_t *s, const char *name)`: 0 if `name` would be accepted, `AM_DS_REFUSE_FULL` (1) if `count >= MAX` (checked first, as `am_disk_select_add` does, `am_disk_select.c:56`), `AM_DS_REFUSE_LONG` (2) if the name is 64 or more characters. `ks_catalog_entry` (`main.c:1851-1875`) calls it when `am_disk_select_add` returns 0 and prints `[R0564] not in the catalogue: <name> (full)` or `(name too long)` (ADR D6.2); a name is still refused, never truncated.
- In the boot (`main.c:2017-2020`): `am_disk_select_init`, the walk, **`am_disk_select_sort(kbd_input_disk_select())`, then the print loop `[R0564] catalogue <i>: <name>` (i = 1..N, G1-8)**, then the boot load (`:2020`); the lookup at `:2033` therefore finds a sorted index. The sort precedes the lookup because `current` is an index (ADR D6.4, R2-1).
- The gesture (`am_disk_select_take`, `am_disk_select.c:152-170`) is unchanged and cycles the sorted order.

### 6.4 The latch and the render's drawing state (`am_fb_rpi4.c`)

```c
typedef struct am_fb_panel {
    uint8_t  buf[2][AM_FB_PANEL_BYTES] __attribute__((aligned(64)));   /* 163,840 B: the panel, double-buffered */
    uint32_t pal[16];                          /* index -> XRGB8888, from the 12-bit values by expand_12_to_xrgb8888 */
    char     cell[AM_DM_ROWS][AM_DM_COLS];     /* the logical text rows now on the panel (1,280 B) */
    uint8_t  attr[AM_DM_ROWS];
    uint16_t stale[2];                         /* per buffer, one bit a text row: rows the buffer lacks */
    uint8_t  back;                             /* the buffer the next render draws into; the other is the latched one */
    uint8_t  want;                             /* the menu is open or inserting */
    uint8_t  swap_pending;                     /* a render has completed since the last latch */
    uint8_t  mark;                             /* the Inserting row was just rendered; the next latch records it */
    uint32_t latches;                          /* latch points reached */
    uint32_t row_latch_n;                      /* `latches` at the latch that first carried the Inserting row */
    uint64_t row_latch_head;                   /* fb->fc.head at that latch (flip images) */
} am_fb_panel_t;
```

All members are core-0 words (the latch and the render both run on core 0); the object is a file-scope static of `main.c`, attached once with `am_fb_rpi4_panel_attach(&g_fb, &g_panel)`. The 12-bit values come from `AM_FB_PANEL_RGB12[4]` (section 8) through the same `expand_12_to_xrgb8888` the Denise table uses (`am_fb_rpi4.c:430`, `:846`), so a panel colour and a Workbench colour of the same value are the same XRGB word.

`void am_fb_rpi4_panel_latch(am_fb_rpi4_t *fb)` (core 0, no core-2 load, no clean, no mailbox, no UART, no wait, no write to a machine object):

```
if (fb->panel == NULL) return;
p->latches++;
if (p->swap_pending) { p->back ^= 1u; p->swap_pending = 0u; }
fits = (fb->width >= px0 + AM_FB_PANEL_W) && (fb->height >= AM_FB_PANEL_TOP + AM_FB_PANEL_H);
fb->panel_top_x = (p->want && fits) ? (AM_FB_PANEL_TOP ^ 0x80000000u) : 0u;
fb->panel_buf   = p->back ^ 1u;
if (p->mark && fb->panel_top_x != 0u) { p->row_latch_n = p->latches; p->row_latch_head = flip_started ? fb->fc.head : 0; p->mark = 0u; }
```

`flip_started` is `fb->fc_on` (`am_fb_rpi4.h:191`) in an `AM_CORES_FLIP` build, else 0 (`fb->fc` exists only under `AM_CORES_FLIP`, `:192`). Call points (ADR D4.3): in images with the cut started, **in `ks_cut`** (`main.c:2089`), **inside its `!lace || lof` gate, after `fc0_cut`** (`:2098`); in images without the cut or with the flip core not started, **in `gov_present_gated`** (`:1419`) inside the same gate, after the flip or `fc_cut_publish()` (`:1453`). `ks_cut`'s contract comment (`:2086`) gains one clause (the latch's two stores and one load-and-store of core-0 words); ADR-0084 D14.3's description is annotated (Amends row 23a).

`int am_fb_rpi4_panel_row_published(const am_fb_rpi4_t *fb)` (pure core-0 reads): flip started (`fb->fc_on`): `fb->fc.head - p->row_latch_head >= 2` (the first publication after the latch can be of the buffer closed at that latch's own cut; the second is of a buffer whose every row was drawn after it); otherwise `p->latches > p->row_latch_n` (the next latch point after the one that first carried the row). 0 while `p->mark` is set or `row_latch_n` was never recorded. The rule may claim publication a field late, never early (ADR D7.3).

### 6.5 The render (`ks_menu_step`, core 0, into the back buffer)

```c
void am_fb_panel_set_row(am_fb_panel_t *p, unsigned text_row, const char cells[80], unsigned attr);   /* logical: marks the row changed if it differs */
unsigned am_fb_panel_render(am_fb_panel_t *p);   /* draws changed rows and the back buffer's stale rows; returns the number of text rows drawn */
void am_fb_panel_show(am_fb_panel_t *p);         /* at open: both stale masks full, cell[] cleared, want = 1 */
void am_fb_panel_hide(am_fb_panel_t *p);         /* want = 0 (no erase: every window row is redrawn each field, ADR Context 10) */
```

`am_fb_panel_render` draws into `p->buf[p->back]` the rows `changed | stale[back]`, clears `stale[back]`, sets the changed rows in `stale[back ^ 1]`, and sets `swap_pending = 1` if it drew anything. The bound is ADR D4.6's: with *k* renders into the back buffer between two latches, each of *c* changed rows, a render draws at most *k·c + c* rows and never more than 16. A text row draws 8 index rows x 640 bytes: glyph rows from the font of section 7, 8 pixel bytes per cell per glyph row: foreground index 1 and background 0 for TEXT, 0 and 3 for BAR; for RULE the whole text row is index 0 except index rows 3 and 4, filled with index 2 across all 640 columns. A byte outside `0x20..0x7E` draws the substitute glyph (7).

Several keys decoded in one field cost one render (the union of their rows, D4.6): the composer runs once per `ks_menu_step`.

### 6.6 What `ks_menu_step` composes and when

At each field with `hv.state != CLOSED` (or when it just became CLOSED): `am_dm_row_text` for the 16 rows with `am_dm_names_t.entry` reading `am_disk_select_t` (`kbd_input_disk_select()`), `foreign = AM_KS_DISK_IMAGE` (`main.c:1679`), then `am_fb_panel_set_row` per row, then `am_fb_panel_render`; after the render, if the status is `INSERTING` and the row is new, `p->mark = 1`. On the first field with `state != CLOSED`, `am_fb_panel_show` precedes it; on `CLOSED`, `am_fb_panel_hide`. The panel's pixels never exist while `want` is 0.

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

The provenance steps (ADR D5.3) are Gate 3's work and are listed here only to fix the files: (1) the drawing is drafted by Claude at Gate 3 in one commit, with the statement that no font file or font image was opened while drawing (certifying what was opened, not the drafter's recall, D5.3 (3)); (2) `releases/R0564_Disk_Menu/tests/host/font_compare.py`, `docs/gate0/font_compare.py` extended to the 96 glyphs, to every 8x8 PSF font installed on the build machine, listing per font the identical glyphs and **per glyph the least distance over shifts of one column and one row each way**, printing distances and font names only; its output `releases/R0564_Disk_Menu/docs/font_compare_out.txt` is committed; (3) his judgement at boot 4 is the last step. Not seeded from `flip_cal.c`; not Topaz; no ROM bytes.

---

## 8. The four Workbench 1.3 colours (Q11 a: "cited from the RKM at Gate 1")

**Search.** The project's Authorized Technical Ground Truth for the machine is the Amiga Hardware Reference Manual, the ROM Kernel Reference Manuals and the MC68000 PRM (Manifest 4.3.1, `Aminds_Development_Manifest_v2.2.md:700-710`). This session looked, on this machine and in the repository, for any text or PDF copy of them or of Workbench documentation:

- `docs/` holds `A500_R6 Glossary 1989.pdf`, ADRs and research notes; no AHRM or RKM text, no `docs/sources/`. `grep -rIl -i workbench docs releases src include tests tools` finds only prose about the *Workbench 1.3 title* (the acceptance disk), not a palette.
- `find / -iname '*.pdf'` finds the Arm ARM (`/home/francesco/aminds-sources/ddi0487/`), the glossary, the MC68000 manuals under `/home/francesco/aminds-build/r0563-gate0/src_pdf/` (68000 user manual and PRM: no Amiga software palette) and third-party icon PDFs. No RKM, no Workbench manual.
- The release records cite the AHRM by node (`node0067`, `node0085`, ...): that node corpus is the ADCD 2.1 online set (`http://amigadev.elowar.com/read/ADCD_2.1/`, see `releases/R0564_Disk_Menu/docs/sources/intuition_keyboard_pointer.txt`, written by the main session). This session fetched **every node of its `Libraries_Manual_guide` (1,559 nodes, plain `http`; the site's TLS certificate has expired, so `WebFetch` refuses it)** and searched them for a default Workbench palette: the Preferences chapter (`node0224`) declares `UWORD color0..color3` under "Workbench Screen colors / Standard default colours" and gives **no values**; `node0322` says only that a ViewPort takes "the user's default Workbench colors"; a search for the candidate hex words found nothing that is a palette. The AHRM (`Hardware_Manual_guide`) was not crawled: it describes COLOR registers, not Workbench's defaults.

**What the repository does carry** are two *observations of the machine running Workbench 1.3*, not citations of a manual: `releases/R0462_Drive_And_Medium/docs/gate4/kickstart_host_run.md:100-101` ("the Workbench 1.3 palette (`color0=05A` blue, `color1=FFF` white, orange present, ~7 distinct colours)", the host model), and `releases/R0540_Cores_Allocation/docs/gate4_board_sitting.md:79` (`color00=$005A` on the board). They give two of the four values, `COLOR00 = $05A` and `COLOR01 = $FFF`, and only as read from a running machine; the other two are not stated in numbers anywhere found. **Under the Manifest's rule (6.4, No Fabricated Knowledge) the missing values are not supplied here from memory.** The spec does not state any value as a fact.

**Resolution, in the order proposed:**

1. **Cite an authorized text before Gate 3 starts, if one exists.** The main session or Francesco supplies (a 1.3-era Commodore manual, e.g. the Workbench 1.3 manual or the 1.2/1.3 RKM Libraries & Devices, which the ADCD 2.1 set does not carry, as the Q16 source record also found)  the page or node of the ROM Kernel Reference Manual (Libraries and Devices, Intuition, the Workbench screen's default colours) that gives Workbench 1.3's four colours, and the four values are written into the constant below with that citation in the comment. The citation must carry the claim; one that does not is blocking.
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
- **Under the option:** the menu unit and its calls from `kbd_input.c` (the filter in the three sinks, `sink_host`'s binding), the font, `am_fb_panel_*`, `fb_on_line`'s per-line test and `fb_panel_line`, the latch in `ks_cut` and `gov_present_gated`, `ks_menu_step` and the menu's prints and status fields. **Unconditional:** `am_packet.h`'s HOST type, bound and constant; the bridge's fourth sink and two counters; the status line's `kbd_host`; the port's two functions; the bound, the sort and the prints of the catalogue; `ks_disk_swap`'s outcome and `g_df0_drive` with the restore rule. The hash image is built with the menu (D8.3); the calibration image is not.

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
| **T-FILTER** | `test_dm_filter.c` (the prototype `docs/gate0/filter_proto.c` rebuilt on the **implemented units** `am_disk_menu.c` and `src/hal/am_input_port.c`) | P1 identity with the menu never opened (200 of 200 seeds, SEQ gaps included); P2 no orphan BREAK, no stuck key, Caps Lock equal to the RP2040's, buttons released at quiescence; P3 the same with SEQ gaps; P4 no MAKE reaches the queue while open; **plus** (C5): a full queue (4,096 events) and refusals at open (the BREAK refused, the bit left for the recovery, the later physical BREAK still dropped), at close and while open; RESET while open (the close's pushes before the RESET's); keyboard ATTACHED and DETACHED while open; DEV_STATUS attach and detach per class while open (the close then pushes no button of a detached class); **mutants**: forward the owned BREAK; release Caps Lock at open; open without releasing; RESET pushed before the close; a detach not clearing the wire word; a MAKE while closed not clearing `owned` | each property 0 violations over 1,000 seeds x 20,000 steps; **every mutant fails** (a mutant that passes is a FAIL) |
| **T-MENU** | `test_dm_menu.c` | the state machine of 5.3: keys, paging at 256 entries (26 pages of 10; the last page has 6); wrap; Return with each drive-word value (`SAME` only from `ks_field`, never from the menu); the request consumed exactly once (`seq` against `taken`); the outcome word for each row of D7.2 (open or closed, the status text); RESET while open; every key but F12, Esc and RESET ignored before the first view after an open (a Return there posts nothing); the inserting state (F12 and Esc ignored before and after the take, RESET closing it with the request still posted and its outcome then consumed while closed); a gesture latched before the open and taken in the same field as the menu's request (the take's re-check gives `REFUSED_PENDING` or `SAME`); D2.6's close on `ARMED` run from `host_step`, never from the driver group; `am_dm_row_text` for every row (the strings of 6.1, the cut of a 63-character name, the position `n/N`) | 0 failures |
| **T-CAT** | `test_dm_catalogue.c`; `releases/R0479_Runtime_Disk_Change/tests/test_disk_select.c` unchanged | bound 256 (257th refused, `AM_DS_REFUSE_FULL`); names of 63 characters accepted and 64 refused (`AM_DS_REFUSE_LONG`); the sort (case-insensitive, total order, stable, a card order that is not alphabetical as Context 13's); the sort **before** the boot lookup (an unsorted card whose power-on diskette is not the first entry still gives `current` on it); the lookup failing (case differing from the card's; past the bound; 64 characters or longer; no `.adf` suffix) gives `FOREIGN`, found gives `CATALOGUED`; the refusal-print texts | 0 failures; `disk_select` (R0479) passes unchanged |
| **T-PANEL** | `test_dm_panel.c` + `run_panel_tests.sh` (builds the scratch copy of `am_fb_rpi4.c` three ways: standard, `-DAM_CORES_FLIP`, as R0550's runner does, `releases/R0550_Presented_Area/tests/host/run_presented_area_tests.sh:9-16`; all with `-DAMINDS_DISK_MENU`) | **closed:** every row's bytes equal today's `fb_on_line`'s over a line set that includes short lines, both parities, 672 and 640 wide; **open:** the panel exactly inside its rectangle (columns `[px0, px1)`, rows 128..383), at 672 and 640 wide, LACE clear and set, **on short lines** (the span whatever `n`), Denise's pixels outside it; a grant narrower than `px0 + 640` hides the panel; the stale-row masks (each buffer current after any sequence of changes and latches, with *k* = 1, 2 and up to 8 renders between two latches, page changes included, each render's row count within *k·c + c* and at most 16); the latch never shows half a panel in images with a flip (a render between two latches does not change `panel_buf` until the latch; single-buffered images excluded, R-DM-SINGLEBUF); `am_fb_rpi4_panel_row_published` (both rules, never early) | 0 failures in each of the three builds |
| **T-HASH** | `test_dm_hash.c` (the same scratch build with `-DAM_CORES_FRAME_HASH`, a stub `bh_frame_row` recording its arguments) | the stream of `bh_frame_row(vpos, units, flags, colour)` calls is **identical** with the menu open and closed over a field of lines (the tap is the first statement, before any menu pixel); plus `tests/check_board_hash.sh` (12) (`:333-362`) re-run and passing | stream equality; the check passes |
| **T-ID** | `check_fb_on_line_identity.sh` (runs the two builds and the comparison) | the operational definition of ADR Acceptance 10: **the base build** = the shipped recipe (F image, `r0559-bench-f`, disk `Wb13_1.adf`; `releases/R0559_Lazy_Audio/docs/gate5_freeze.md:34`) at `a2b1e900`, same toolchain (`aarch64-none-elf-gcc`, arm-gnu-toolchain 15.2.rel1 under `~/.local/opt/`) and flags; **it counts only if its `kernel8.img` is byte-identical to the shipped file** (sha256 `a0c8f9dc...`, `/home/francesco/aminds-target-images/SHA256SUMS:1`), else T-ID is not run, the difference is recorded and the release returns to Gate 1; **the ON build** = R0564's F image, same recipe, option ON; `aarch64-none-elf-objdump -d --no-show-raw-insn` of `fb_on_line` from each ELF; the two existing store loops (woven and doubled, from each loop's head label to its back-branch) compared instruction by instruction with addresses removed, in-function branch targets replaced by their offset from the loop's head, outside-function targets and literal addresses by the symbol `objdump` names, **registers not renamed** | **pass:** the two loops' normalised sequences equal, and the only other difference in `fb_on_line` the one compare, the one branch, the one call and their argument set-up (section 6.2). A difference returns the release to Gate 1. The script has a `--selftest` that feeds it a copy with one register changed and requires a fail |
| **T-SWAP** | `test_dm_swap.c`, `extract_menu_driver.sh` (R0529's method: the board's driver text extracted verbatim at build time, `releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh`; extracts `ks_card_write`, `ks_card_load`, `g_ks_card`, `ks_persist`, `ks_disk_swap`, `ks_swap_boundary`, `ks_menu_step` and the restore rule) | both requesters reach `ks_disk_swap`; **each outcome of D7.2, forced through the fake card and the machine, gives the table's `current`, drive word, status text and open-or-closed menu**; the boot with a failed load leaves the drive word `EMPTY`; a failed load followed by a request on the same entry swaps (D5's recovery); the hash image refuses, and `current` is back on `prev` after its refusal **for the gesture too**; a boot whose power-on name is not an entry gives `FOREIGN`, the drive row shows the power-on name, Return on entry 0 swaps (no `SAME`), and a refused eject from `FOREIGN` leaves `FOREIGN`; `SAME` at first sight and at the take; the take made by the 6-field bound when no publication carries the row (`dm_take_late` counted) | 0 failures; the `ks_disk_swap` call order (R10 (h)) unchanged |
| **T-FONT** (ADR Acceptance 12) | `check_menu_font.sh` | `gen_menu_font.py --check` (the table equals the drawing's regeneration; the rules hold); `font_compare_out.txt` exists, lists the shift-tolerant distances, and contains no glyph bits | exit 0 |
| **T-STRUCT** | the existing scripts, amended **where they live** (ADR Consequences) | see 10.3 | every listed check passes after the amendment, each in the commit that changes the shape |

### 10.3 The structure checks, each amended where it lives or stated as still holding

| check | action |
|---|---|
| `tests/check_input_boundary.sh` (2), `:117-129` | amended (3.4) |
| `tests/check_pointing_integration.sh` (4), `:122-125` | **still holds, unchanged**: the call `am_input_bridge_init(&g_bridge, sink_event, sink_reset, sink_pointing, sink_host, ...)` keeps the checked prefix (G1-3) |
| `tests/check_component_observation.sh` | rows amended: `%GROUP_PORT` (two names), `%GROUP_DRV` (`sink_host`, `kbd_input_disk_menu`), R3's object list `:923` (`g_disk_menu`), row (13) (`ks_menu_step` after the gesture's block, `g_df0_drive`'s writers); **a new row** for the menu unit (5.6); R8's set (`ADR-0068:856`) unchanged and re-run |
| `tests/check_audio_lazy_structure.sh` (d), `:290-304` | every new `memset`/`memcpy` (the filter's clears of `owned`, `am_disk_menu_init`, `am_fb_panel_show`'s clears, the render's bulk fills if written as `memset`) added with its disposition `Z` or `O` |
| `tests/check_board_hash.sh` (7), `:253` | **amended (section 12, finding F-1)**: its `awk` matches the literal line `static void ks_disk_swap(am_machine_t *m, const char *name)`; the return type change breaks it, so the pattern becomes `static am_dm_outcome_t ks_disk_swap(...)` |
| `tests/check_board_hash.sh` (12), `:333-362` | still holds (the frame-hash tap stays first), re-run |
| `tools/check_rpi4_boot_image.sh`, `:448` | **amended (F-1)**: `awk '/^static void ks_disk_swap/,/^}/'` becomes `/^static am_dm_outcome_t ks_disk_swap/`; the script is run on every new image |
| `releases/R0529_Disk_Swap_Amiga_Time/tests/host/extract_swap_driver.sh:16`, its mutants `mutate_swap_driver.sh:80`, `mutate_swap_observation.sh:141-161` | **amended (F-1)**: the extraction pattern `^static void ks_disk_swap\(`, and mutants that delete a bare `return;` in `ks_disk_swap` (`:161`) need the new `return <outcome>;` text (an API-shape change, the one kind of edit an older test file may take) |
| `tests/check_display_window_spelling.sh` | the panel's constants are new and spelled once (A3.D10): re-run, amended if it counts the header's definitions |
| `tests/check_flip_log_grammar.sh`, `check_cores_log_grammar.sh`, `check_input_integration.sh:168` | re-run against a capture that has the new status fields and `[R0564]` lines; amended only if a grammar rejects them |
| `tools/check_rpi4_boot_image.sh` | run on every new image |

---

## 11. The board sitting (outline only; the run sheet, in Italian, is Gate 3's)

Francesco's steps; every kernel from one commit, in `/home/francesco/aminds-target-images/`. Q17 (a) merges the ADR's boots 1 and 3, so the boots are numbered 0, 1, 2, 4, 5.

| boot | kernel | what it shows |
|---|---|---|
| **0** | none first: **Q18 (a): he saves the RP2040's flash** (BOOTSEL; `picotool save -a -v <file>`, the tool and the exact command cited by Gate 3 from its own `help save`, ADR D8.5), records the sha256; **then** reflashes R0564's `aminds_kbd.uf2` and boots `kernel8-r0559-shipped.img` | keyboard, mouse, joystick as before; each F12 press: `kbd_bad_frame` +1 (rarely +2) and `kbd_seq_gaps` +1, held keys released, nothing else; failure rule: ADR boot 0 |
| **1** | `kernel8-r0564-h.img` (hash image, menu present) on *Workbench 1.3* | the first 3,000 fields with the menu never opened (the `[R0564] menu opened at field <f>` line shows the field of the first open), then the Shell as Q16 (a) decides, type, F12 with a letter held, type while open, Return to show `this image keeps its diskette`, Esc; `board_compare` PASS over the whole capture; `dm_orphan` 0; the capture undamaged, so the menu is used before three minutes (R-UART-RX-DAMAGE) |
| **2** | `kernel8-r0564-f.img` on *Spooky Town* | menu never opened: rule L in every window (`lead_min_us >= -5000`), `throttled` 0, against F1's worst (-2,546 us) |
| **4** | `kernel8-r0564-p.img` (core-0 probe) on *Spooky Town* | the menu opened at a stated time through the t = 30-45 windows, moved, closed: the draw bracket and rule L with the menu open; **his approval of the glyphs, in his words** |
| **5** | `kernel8-r0564-f.img` on *Eon* (disk A in the drive, disk B in the catalogue) | at the disk-2 icon: F12, choose disk B, Return; eject, 100 empty fields, insert; the "EON" end title |

---

## 12. Open items, and what the ADR leaves out or has wrong

### 12.1 Left to Gate 3 or earlier (not decided here)

1. **The palette's four values and their RKM citation** (section 8): needed **before Gate 3 writes `am_fb_rpi4.h`**; if no manual text carries them, his decision on the fall-back.
2. **Q16 (a): Intuition's keyboard control of the pointer**: the main session's source record `releases/R0564_Disk_Menu/docs/sources/intuition_keyboard_pointer.txt` quotes ADCD 2.1 (`Libraries_Manual_guide/node01F0`: Amiga key + cursor keys move the pointer; Left Alt + an Amiga key = left button), but its section 5-6 states that the text carries no version qualifier and **does not settle that Kickstart 1.3 (V34) has the feature**. Per Q16 (a)'s own last sentence ("If no source is found, (b) applies"), whether (a) stands for 1.3 is open until a 1.3-era source or his word.
3. **Q18 (a): a `picotool` built with USB support**, its `help save` and the way back onto the device (UF2 through BOOTSEL, or `picotool load`) cited by Gate 3 before the run sheet (ADR D8.5; the picotool built for the SDK has no `save`).
4. **The glyph drawing** (D5.3): drafted at Gate 3, approved by him at boot 4; the comparison run and its output committed.
5. **R-DM-FWHASH**: both hashes recorded, the search for `b7de1f53...`, the saved flash compared with the rebuild.
6. The shipped `kernel8-r0559-shipped.img` stays in the delivery directory through the sitting (ADR D8.2, R2-7 (a)).
7. The exact build flags of the base and ON images for T-ID come from R0559's and R0562's freeze records (10.1).
8. Amends rows 1-29: the annotations are applied inline at the ratification's date by the main session ("applied at ratification" in the ADR); this spec does not write them.
9. The Italian run sheet and the per-boot log names (ADR table).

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
| **F-8** | The ADR's status line says "Status: PROPOSED, revision 3 ... Not ratified" (`:3`) in the copy at this commit; the ratification (2026-11-17) is not yet written there | ADR `:3` | the main session's to update, with the annotations (12.1 item 8) |
| **F-9** | `[R0564] catalogue n: <name>` leaves `n` undefined | ADR `:171` | G1-8: 1-based |

Nothing found contradicts a ratified decision. The ADR needs no redesign for any of F-1 to F-9.
