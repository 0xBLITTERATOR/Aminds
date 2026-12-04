/*
 * am_disk_menu.h - R0564 (ADR-0086, ratified 2026-11-17; spec
 * releases/R0564_Disk_Menu/specs/disk_menu.md sections 4-6): THE DISK MENU.
 *
 * F12 (an AM_PKT_HOST packet, never a key of the guest) opens a panel that
 * lists the catalogue; the arrows choose, Return asks for the diskette, Esc or
 * F12 close. While the menu is open the guest receives no keyboard or
 * pointing event, and it never receives the release of a key it did not see
 * pressed (ADR-0086 D2).
 *
 * A PORTABLE HAL UNIT (no MMIO, no I/O, no allocation, no file-scope state),
 * compiled in the board image and in R0564's host tests, as am_disk_select
 * is. It calls no am_disk_swap_*, am_disk_io_*, am_disk_select_*,
 * am_storage_* or UART function and reads no am_disk_select_t, am_disk_swap_t
 * or g_df0_drive (ADR-0086 D3.4): what it knows of the drive and of the
 * catalogue is THE VIEW the driver writes. Its pushes go into the input port
 * through the port's own push functions; it calls no model.
 *
 * THREE GROUPS, and every member of am_disk_menu_t carries one owner tag:
 *   [host]   written only by the host group: the filter and the host entries,
 *            called from kbd_input.c's four sinks, and the step called from
 *            kbd_input_poll (am_disk_menu_init's one memset at wiring is
 *            exempt by name, as am_input_port_init's is);
 *   [driver] written only by the driver group, called from main.c's
 *            ks_menu_step on the bus thread (core 0);
 *   [pure]   functions that read no member (the panel's text composer).
 * The two groups meet only through three hand-off words: the REQUEST (host to
 * driver), the OUTCOME and the VIEW (driver to host). A request is pending
 * while (req >> 16) != taken; an outcome is new while (out >> 16) != seen.
 * The hand-off words are volatile and packed (seq << 16) | payload, written
 * in ONE store. Both groups run on core 0 in program order (the decode runs
 * only inside a call, ADR-0086 Context 9), so no barrier is needed; `seq` is
 * compared by inequality only. The cross-group reads are exactly two:
 * am_disk_menu_drv_poll (the driver reads req, state, cursor, status,
 * awaiting_view) and am_disk_menu_counters (the status line's diagnostic read
 * of the five counters). tests/check_component_observation.sh pins it.
 */
#ifndef AMINDS_AM_DISK_MENU_H
#define AMINDS_AM_DISK_MENU_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "am_disk_outcome.h"

/* The panel's grid (ADR-0086 D3.3, D4.4, Question 4 (a)). main.c ties these to
 * am_fb_rpi4.h's AM_FB_PANEL_* with one _Static_assert (spec C-11). */
#define AM_DM_COLS               78u   /* 624 / 8 (R0575, ADR-0086 A5.4: the panel's text grid; was 80, 640 / 8) */
#define AM_DM_ROWS               16u   /* 256 / 16 */
#define AM_DM_COUNT_LAST         (AM_DM_COLS - 2u)   /* R0575 (A5.4): the cell the position count a/b ends at (was the literal 78 of 80: the cell left of the last) */
_Static_assert(AM_DM_COUNT_LAST == AM_DM_COLS - 2u && AM_DM_COLS == 78u && AM_DM_COUNT_LAST == 76u, "R0575 A5.4: the menu's grid is 78 cells and the count ends at cell 76");
#define AM_DM_PAGE               10u   /* 16 - (title + drive + 2 rules + status + help) */
#define AM_DM_NAME_COL           2u    /* the list row's first name cell; cells 0-1 are the cursor margin */
/* ADR-0084's longest legitimate gap in core 2's consumption, 4 fields
 * (docs/adr/0084-flip-core.md:263), plus one presentation unit, at most 2
 * fields under LACE (ADR-0086 D7.3). */
#define AM_DM_TAKE_BOUND_FIELDS  6u

/* The menu's keys, as post-keymap Amiga raw codes (ADR-0086 D3.2;
 * src/hal/usbhid/am_keymap.c, am_keymap.h AM_KEY_CAPSLOCK). */
#define AM_DM_KEY_UP      0x4Cu
#define AM_DM_KEY_DOWN    0x4Du
#define AM_DM_KEY_RIGHT   0x4Eu
#define AM_DM_KEY_LEFT    0x4Fu
#define AM_DM_KEY_RETURN  0x44u
#define AM_DM_KEY_ESC     0x45u
#define AM_DM_KEY_CAPS    0x62u
#ifdef AM_EXT_DRIVES
/* R0572 (ADR-0086 Amendment A3.2; spec 3.1): F1-F4, the Amiga raw codes 0x50-0x53 (AHRM node019B), select the tab of DF0-DF3 */
#define AM_DM_KEY_F1      0x50u
#define AM_DM_KEY_F2      0x51u
#define AM_DM_KEY_F3      0x52u
#define AM_DM_KEY_F4      0x53u
#endif

/* States (ADR-0086 D3.1). */
#define AM_DM_CLOSED      0u
#define AM_DM_OPEN        1u
#define AM_DM_INSERTING   2u

/* The status row's value (ADR-0086 D3.3, D7.2). */
enum {
    AM_DM_ST_NONE = 0,
    AM_DM_ST_NOCAT,
    AM_DM_ST_INSERTING,
    AM_DM_ST_REFUSED_PENDING,
    AM_DM_ST_REFUSED_EJECT,
    AM_DM_ST_REFUSED_KEPT,
    AM_DM_ST_EMPTY_LOAD,
    AM_DM_ST_EMPTY_ARM,
    AM_DM_ST_REFUSED_HASH
#ifdef AM_EXT_DRIVES
    ,
    AM_DM_ST_REFUSED_INDRIVE,   /* R0572 (A3.7) */
    AM_DM_ST_REFUSED_IDENT
#endif
};

/* caps_pending (ADR-0086 D2.2). */
#define AM_DM_CAPS_NONE   0u
#define AM_DM_CAPS_MAKE   1u
#define AM_DM_CAPS_BREAK  2u

/* The view the driver writes once a field while the menu is not closed
 * (ADR-0086 D3.4): `current` is the catalogue's current index (the entry in
 * the drive, or the incoming one during ADR-0071's interval; with FOREIGN it
 * names nothing in the drive); `place` is where the cursor goes at the first
 * view (current when CATALOGUED, else 0); `drive` an am_dm_drive_t; `busy`
 * am_disk_swap_busy. */
#ifdef AM_EXT_DRIVES
/* R0572 (ADR-0086 Amendment A3.6; spec 4.1): the per-unit block of the view, [driver]. conn: the tab is connected; drive: am_dm_drive_t (FOREIGN
 * only for unit 0); idx: the catalogue index of the diskette the drive holds or, during its interval, the incoming one (meaningful with CATALOGUED);
 * place: idx when CATALOGUED else 0; light: the form (AM_DM_LIGHT_*; 0 when not connected). The members above stay for unit 0 and keep today's meaning. */
typedef struct {
    uint16_t count; uint16_t place; uint16_t current; uint8_t drive; uint8_t busy;
    uint8_t  pend_unit;                       /* the unit whose ADR-0071 interval runs, or 0xFF none */
    struct { uint8_t conn; uint8_t drive; uint8_t light; uint8_t pad; uint16_t idx; uint16_t place; } u[4];
} am_dm_view_t;
#else
typedef struct { uint16_t count; uint16_t place; uint16_t current; uint8_t drive; uint8_t busy; } am_dm_view_t;
#endif

/* The driver's copy of the host half, from am_disk_menu_drv_poll. awaiting: no
 * view written after the open has been read yet. */
typedef struct { uint8_t state; uint8_t status; uint8_t awaiting; uint16_t cursor; uint16_t req_seq;
                 uint16_t req_index_plus1; uint8_t pending;
#ifdef AM_EXT_DRIVES
                 uint8_t tab; uint8_t req_unit;   /* R0572 (A3.6): the selected tab; the unit of the request word (bits 14-15) */
#endif
               } am_dm_hostview_t;

/* The filter's counters (ADR-0086 D2.10), for the status line. */
typedef struct { uint32_t opens, withheld, released, dropped, orphan; } am_dm_counters_t;

typedef struct am_disk_menu {
    uint8_t           state;             /* [host] AM_DM_CLOSED / _OPEN / _INSERTING */
    uint8_t           awaiting_view;     /* [host] set at open; cleared once a view written after the open is read */
    uint32_t          view_seq_at_open;  /* [host] the view's view_seq as read at the open */
    uint16_t          cursor;            /* [host] 0-based entry index; the page is cursor / AM_DM_PAGE */
    uint8_t           status;            /* [host] the status row's AM_DM_ST_* value */
#ifdef AM_EXT_DRIVES
    uint8_t           tab;               /* [host] R0572 (A3.6): 0..3, the selected tab; the open sets it to 0 */
#endif
    uint8_t           owned[16];         /* [host] raw codes whose later BREAK the guest must not get (128 bits) */
    uint8_t           caps_pending;      /* [host] AM_DM_CAPS_NONE / _MAKE / _BREAK: the RP2040's lock moved while open */
    uint8_t           btn_wire;          /* [host] the last BTN word seen on the wire */
    uint8_t           sw_wire;           /* [host] the last SW word seen on the wire */
#ifdef AM_CORES_USB_PAD2
    uint8_t           sw2_wire;          /* [host] R0578 (ADR-0086 A7.1): the last player-2 SW word (arg & 0x3F) seen on the wire; 0 = none */
#endif
    uint32_t          opens;             /* [host] D2.10: opens */
    uint32_t          withheld;          /* [host] D2.10: key events withheld while not closed */
    uint32_t          released;          /* [host] D2.10: BREAKs attempted at open */
    uint32_t          dropped;           /* [host] D2.10: owned BREAKs dropped while closed */
    uint32_t          orphan;            /* [host] D2.10: BREAKs forwarded for a code the guest does not hold */
    volatile uint32_t req;               /* [host] THE REQUEST WORD: (seq << 16) | (index + 1), one store (AM_EXT_DRIVES: | (unit << 14), A3.6) */
    uint16_t          seen;              /* [host] the seq of the last outcome the host group consumed */
    volatile uint32_t taken;             /* [driver] the seq of the last request the driver consumed */
    volatile uint32_t out;               /* [driver] THE OUTCOME WORD: (seq << 16) | am_dm_outcome_t, one store */
    am_dm_view_t      view;              /* [driver] THE VIEW (count, place, current, drive, busy) */
    volatile uint32_t view_seq;          /* [driver] the view's sequence number, written last */
} am_disk_menu_t;

/* --- wiring ------------------------------------------------------------- */
void am_disk_menu_init(am_disk_menu_t *m);

/* --- [host] group: from kbd_input.c's sinks and kbd_input_poll ---------- */
/* 1 = push the event, 0 = withheld or dropped. */
int  am_disk_menu_filter_key(am_disk_menu_t *m, am_input_port_t *port, am_kbd_event_t ev);
int  am_disk_menu_filter_pointing(am_disk_menu_t *m, am_input_port_t *port, am_pointing_event_t ev);
/* Closes first (D2.7), returns 1: the RESET is pushed after. */
int  am_disk_menu_reset(am_disk_menu_t *m, am_input_port_t *port);
/* AM_PKT_HOST_MENU: open while closed, close while open, ignored while inserting. Other codes: ignored. */
void am_disk_menu_host(am_disk_menu_t *m, am_input_port_t *port, uint8_t fn);
/* Once at the end of kbd_input_poll: resolves the first view and reads the outcome word; closes on ARMED or SAME.
 * Its closed path is one load and one compare. */
void am_disk_menu_host_step(am_disk_menu_t *m, am_input_port_t *port);
/* The status line's one diagnostic read of the five counters. */
void am_disk_menu_counters(const am_disk_menu_t *m, am_dm_counters_t *out);

/* --- [driver] group: from main.c's ks_menu_step -------------------------- */
/* The ONE cross-group read (D3.4): reads req, state, cursor, status, awaiting_view. If take != 0 and a request is
 * pending, it also sets `taken` to the request's seq in the same call (no call in between). */
void am_disk_menu_drv_poll(am_disk_menu_t *m, am_dm_hostview_t *out, int take);
/* Writes the view, then view_seq++ (last). */
void am_disk_menu_drv_view(am_disk_menu_t *m, const am_dm_view_t *v);
/* One store of the outcome word. */
#ifdef AM_EXT_DRIVES
/* R0572 (A3.6; spec 3.2): the outcome word is (seq << 16) | (aux << 8) | outcome, one store; aux is the other unit of REFUSED_PENDING and of
 * REFUSED_INDRIVE, else 0. With aux 0 the word is R0564's. */
void am_disk_menu_drv_outcome(am_disk_menu_t *m, uint16_t req_seq, am_dm_outcome_t o, unsigned aux);
/* The outcome that answers request `req_seq` (and its aux in *aux, NULL allowed), or AM_DM_OUT_NONE (aux 0) if the outcome word's seq differs (C-1). */
am_dm_outcome_t am_disk_menu_drv_answered(const am_disk_menu_t *m, uint16_t req_seq, unsigned *aux);
#else
void am_disk_menu_drv_outcome(am_disk_menu_t *m, uint16_t req_seq, am_dm_outcome_t o);
/* The outcome that answers request `req_seq`, or AM_DM_OUT_NONE if the outcome word's seq differs (C-1). */
am_dm_outcome_t am_disk_menu_drv_answered(const am_disk_menu_t *m, uint16_t req_seq);
#endif

/* --- [pure] group: the panel's text ---------------------------------------- */
typedef struct { const char *(*entry)(void *ctx, unsigned index); void *ctx; const char *foreign; } am_dm_names_t;
#define AM_DM_ATTR_TEXT 0u
#define AM_DM_ATTR_BAR  1u    /* the cursor row: inverse */
#define AM_DM_ATTR_RULE 2u    /* a separator */
/* The cell written where a name too wide for its row is cut (spec 6.1): a byte outside 0x20..0x7E, which the
 * renderer draws as the substitute glyph (ADR-0086 D5.1). */
#define AM_DM_CELL_CUT  0x7Fu
/* Composes text row `row` (0..15) of the panel into out[AM_DM_COLS] (ASCII and bytes >= 0x80 as they are; the renderer maps what
 * is outside 0x20..0x7E to the substitute glyph) and returns the row's attribute. hv: the host half (state, status,
 * cursor), v: the view, n: the catalogue's names as the driver reads them. `answered` (C-1, ADR D3.4): the outcome that
 * answers the posted request (am_disk_menu_drv_answered), or AM_DM_OUT_NONE. When it is not NONE it OVERRIDES hv->status
 * for the status row (blank for ARMED and SAME), so `Inserting` is never drawn for a request already answered. The cursor
 * drawn is hv->awaiting ? clamp(v->place) : hv->cursor (N-8). Pure: no state. */
#ifdef AM_EXT_DRIVES
/* R0572 (ADR-0086 Amendment A3.3-A3.5; spec 2): the composer gains `aux` (the outcome's) and a span output - cells [c0, c1) of the row drawn in the
 * cursor bar's colours - and composes the tab row, the drive row of the selected tab, the marks and the per-drive statuses. */
typedef struct { uint8_t c0; uint8_t c1; } am_dm_span_t;
unsigned am_dm_row_text(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t answered, unsigned aux,
                        const am_dm_names_t *n, unsigned row, char out[AM_DM_COLS], am_dm_span_t *span);
/* The light's forms (A3.8-A3.10; spec 6.3, 6.4) and THE FORM FUNCTION, in the [pure] group (reads no member, calls nothing): OFF when the motor latch is
 * 0; LIT when it is 1 and the drive was not written within W = 8 x 71,051 colour clocks (a stamp of 0 or of the future is not written); WRITE when it was,
 * at phase (fields >> 2) & 1 == 1, else LIT. */
#define AM_DM_LIGHT_OFF        0u
#define AM_DM_LIGHT_LIT        1u
#define AM_DM_LIGHT_WRITE      2u
#define AM_DM_LIGHT_WINDOW_CCK 568408ull
unsigned am_dm_light_form(unsigned motor, uint64_t last_write_cck, uint64_t now_cck, uint32_t fields);
#else
unsigned am_dm_row_text(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t answered,
                        const am_dm_names_t *n, unsigned row, char out[AM_DM_COLS]);
#endif

#endif /* AMINDS_AM_DISK_MENU_H */
