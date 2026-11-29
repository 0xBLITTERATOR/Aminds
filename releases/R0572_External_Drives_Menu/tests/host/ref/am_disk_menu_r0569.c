/*
 * am_disk_menu.c - R0564 (ADR-0086 D2, D3, D7; spec sections 4-6). The
 * contract, the owner tags and the groups are in am_disk_menu.h.
 *
 * NO MMIO, NO I/O, NO ALLOCATION, NO FILE-SCOPE STATE. It decides what the
 * guest receives while the menu holds the keyboard, and what the panel says;
 * main.c acts (the swap, the drawing).
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"   /* AM_PKT_HOST_MENU, AM_PKT_STATUS_ATTACHED, AM_PKT_DEV_*: the shared contract's names (spec 5.1 names the first) */
#include "am_disk_menu.h"

#define DM_SEQ(w)      ((uint16_t)((uint32_t)(w) >> 16))
#define DM_PAYLOAD(w)  ((uint16_t)((uint32_t)(w) & 0xFFFFu))

static int  dm_bit_get(const uint8_t set[16], uint8_t code) { return (set[(code >> 3) & 15u] >> (code & 7u)) & 1u; }
static void dm_bit_set(uint8_t set[16], uint8_t code)       { set[(code >> 3) & 15u] = (uint8_t)(set[(code >> 3) & 15u] | (1u << (code & 7u))); }
static void dm_bit_clr(uint8_t set[16], uint8_t code)       { set[(code >> 3) & 15u] = (uint8_t)(set[(code >> 3) & 15u] & ~(1u << (code & 7u))); }

/* ------------------------------------------------------------------ wiring */

void am_disk_menu_init(am_disk_menu_t *m)
{
    if (m == NULL) {
        return;
    }
    memset(m, 0, sizeof *m);   /* CLOSED, nothing owned, no request, no outcome, the view EMPTY with count 0 */
}

/* -------------------------------------------------------------- [host] group */

/* A request is posted and not yet answered (C-5 (a)). */
static int dm_unanswered(const am_disk_menu_t *m)
{
    return DM_SEQ(m->req) != DM_SEQ(m->out);
}

static void dm_push_ptr(am_input_port_t *port, am_pointing_ev_kind_t kind, uint8_t arg)
{
    am_pointing_event_t ev;

    ev.kind = kind;
    ev.arg = arg;
    (void)am_input_port_push_pointing(port, ev);
}

/* Open (ADR-0086 D2.4; spec 5.2). */
static void dm_open(am_disk_menu_t *m, am_input_port_t *port)
{
    uint8_t attempted[16];
    unsigned i, n;

    m->state = AM_DM_OPEN;
    m->awaiting_view = 1u;
    m->view_seq_at_open = m->view_seq;
    m->status = dm_unanswered(m) ? AM_DM_ST_INSERTING : AM_DM_ST_NONE;
    m->caps_pending = AM_DM_CAPS_NONE;
    m->opens++;
    n = am_input_port_release_held(port, AM_DM_KEY_CAPS, attempted);
    for (i = 0u; i < 16u; i++) {
        m->owned[i] = (uint8_t)(m->owned[i] | attempted[i]);   /* a refused BREAK included */
    }
    m->released += n;
    if (m->btn_wire != 0u) {
        dm_push_ptr(port, AM_PTR_EV_BTN, 0u);
    }
    if (m->sw_wire != 0u) {
        dm_push_ptr(port, AM_PTR_EV_SW, 0u);
    }
}

/* Close (ADR-0086 D2.6; spec 5.2). Keys still held stay owned. */
static void dm_close(am_disk_menu_t *m, am_input_port_t *port)
{
    m->state = AM_DM_CLOSED;
    if (m->caps_pending != AM_DM_CAPS_NONE) {
        bool want = (m->caps_pending == AM_DM_CAPS_MAKE);
        if (want != am_input_port_key_down(port, AM_DM_KEY_CAPS)) {
            am_kbd_event_t ev;
            ev.kind = want ? AM_KBD_EV_MAKE : AM_KBD_EV_BREAK;
            ev.code = AM_DM_KEY_CAPS;
            (void)am_input_port_push_key(port, ev);
        }
        m->caps_pending = AM_DM_CAPS_NONE;
    }
    if (m->btn_wire != 0u) {
        dm_push_ptr(port, AM_PTR_EV_BTN, m->btn_wire);
    }
    if (m->sw_wire != 0u) {
        dm_push_ptr(port, AM_PTR_EV_SW, m->sw_wire);
    }
}

/* The first view after the open places the cursor (spec 5.3). */
static void dm_resolve_view(am_disk_menu_t *m)
{
    if (m->awaiting_view != 0u && m->view_seq != m->view_seq_at_open) {
        uint16_t c = m->view.count;
        uint16_t p = m->view.place;
        m->cursor = (c == 0u) ? 0u : (uint16_t)((p >= c) ? (c - 1u) : p);
        m->awaiting_view = 0u;
    }
}

static uint8_t dm_status_of(am_dm_outcome_t o)
{
    switch (o) {
    case AM_DM_OUT_REFUSED_PENDING: return AM_DM_ST_REFUSED_PENDING;
    case AM_DM_OUT_REFUSED_EJECT:   return AM_DM_ST_REFUSED_EJECT;
    case AM_DM_OUT_REFUSED_KEPT:    return AM_DM_ST_REFUSED_KEPT;
    case AM_DM_OUT_EMPTY_LOAD:      return AM_DM_ST_EMPTY_LOAD;
    case AM_DM_OUT_EMPTY_ARM:       return AM_DM_ST_EMPTY_ARM;
    case AM_DM_OUT_REFUSED_HASH:    return AM_DM_ST_REFUSED_HASH;
    default:                        return AM_DM_ST_NONE;
    }
}

/* Left / Right: the cursor moves by a page, keeping its row in the page, clamped to the last entry; wrapping from the
 * last page to the first and back (spec 5.3). */
static uint16_t dm_page(uint16_t cursor, uint16_t count, int forward)
{
    unsigned pages = ((unsigned)count + AM_DM_PAGE - 1u) / AM_DM_PAGE;
    unsigned page = cursor / AM_DM_PAGE, row = cursor % AM_DM_PAGE, to;

    if (forward) {
        page = (page + 1u >= pages) ? 0u : page + 1u;
    } else {
        page = (page == 0u) ? pages - 1u : page - 1u;
    }
    to = page * AM_DM_PAGE + row;
    return (uint16_t)((to >= count) ? (unsigned)count - 1u : to);
}

/* The menu's key handler, on a MAKE while OPEN (spec 5.3, 5.4). */
static void dm_key(am_disk_menu_t *m, am_input_port_t *port, uint8_t code)
{
    uint16_t count;

    dm_resolve_view(m);
    if (m->awaiting_view != 0u) {
        /* every key but F12, Esc and RESET is ignored before the first view (ADR-0086 D3.2) */
        if (code == AM_DM_KEY_ESC) {
            dm_close(m, port);
        }
        return;
    }
    count = m->view.count;
    switch (code) {
    case AM_DM_KEY_UP:
        if (count != 0u) {
            m->cursor = (uint16_t)((m->cursor == 0u) ? count - 1u : m->cursor - 1u);
        }
        break;
    case AM_DM_KEY_DOWN:
        if (count != 0u) {
            m->cursor = (uint16_t)((m->cursor + 1u >= count) ? 0u : m->cursor + 1u);
        }
        break;
    case AM_DM_KEY_RIGHT:
    case AM_DM_KEY_LEFT:
        if (count != 0u) {
            m->cursor = dm_page(m->cursor, count, code == AM_DM_KEY_RIGHT);
        }
        break;
    case AM_DM_KEY_RETURN:
        if (count == 0u) {
            m->status = AM_DM_ST_NOCAT;
        } else if (dm_unanswered(m)) {
            m->status = AM_DM_ST_INSERTING;   /* an earlier request is never overwritten (C-5 (a)) */
        } else {
            m->req = ((uint32_t)(uint16_t)(DM_SEQ(m->req) + 1u) << 16) | (uint32_t)(m->cursor + 1u);   /* one store */
            m->state = AM_DM_INSERTING;
            m->status = AM_DM_ST_INSERTING;
        }
        break;
    case AM_DM_KEY_ESC:
        dm_close(m, port);
        break;
    default:
        break;   /* ignored by the menu, still withheld from the guest (D2.5) */
    }
}

int am_disk_menu_filter_key(am_disk_menu_t *m, am_input_port_t *port, am_kbd_event_t ev)
{
    uint8_t code = (uint8_t)(ev.code & 0x7Fu);

    if (m == NULL) {
        return 1;
    }
    if (ev.kind == AM_KBD_EV_STATUS) {
        /* in every state, before the state is tested: a fresh keyboard holds nothing (D2.3, D2.5) */
        if (ev.code == AM_PKT_STATUS_ATTACHED) {
            memset(m->owned, 0, sizeof m->owned);
        }
        return 1;
    }
    if (ev.kind != AM_KBD_EV_MAKE && ev.kind != AM_KBD_EV_BREAK) {
        return 1;   /* no other key kind reaches the sink (RESET has its own) */
    }
    if (m->state == AM_DM_CLOSED) {
        if (ev.kind == AM_KBD_EV_MAKE) {
            dm_bit_clr(m->owned, code);   /* a fresh press is the guest's again */
            return 1;
        }
        if (dm_bit_get(m->owned, code)) {
            dm_bit_clr(m->owned, code);   /* a release of a key the guest never saw pressed is dropped */
            m->dropped++;
            return 0;
        }
        if (!am_input_port_key_down(port, code)) {
            m->orphan++;
        }
        return 1;
    }
    /* open or inserting: nothing reaches the queue */
    m->withheld++;
    if (code == AM_DM_KEY_CAPS) {
        /* before the owned update (N-6): Caps Lock is never owned; its edge only records the RP2040's lock */
        m->caps_pending = (ev.kind == AM_KBD_EV_MAKE) ? AM_DM_CAPS_MAKE : AM_DM_CAPS_BREAK;
        return 0;
    }
    if (ev.kind == AM_KBD_EV_MAKE) {
        dm_bit_set(m->owned, code);
        if (m->state == AM_DM_OPEN) {
            dm_key(m, port, code);
        }
        return 0;
    }
    dm_bit_clr(m->owned, code);
    return 0;
}

int am_disk_menu_filter_pointing(am_disk_menu_t *m, am_input_port_t *port, am_pointing_event_t ev)
{
    (void)port;
    if (m == NULL) {
        return 1;
    }
    switch (ev.kind) {
    case AM_PTR_EV_DEV_STATUS:
        /* a detach clears its class's wire word in every state (C-6), and passes */
        if ((ev.arg & AM_PKT_DEV_ATTACHED) == 0u) {
            if ((ev.arg & AM_PKT_DEV_SWITCH) != 0u) {
                m->sw_wire = 0u;
            } else {
                m->btn_wire = 0u;
            }
        }
        return 1;
    case AM_PTR_EV_BTN:
        m->btn_wire = ev.arg;
        return m->state == AM_DM_CLOSED;
    case AM_PTR_EV_SW:
        m->sw_wire = ev.arg;
        return m->state == AM_DM_CLOSED;
    default:
        return m->state == AM_DM_CLOSED;   /* DX, DY: dropped while not closed */
    }
}

int am_disk_menu_reset(am_disk_menu_t *m, am_input_port_t *port)
{
    if (m != NULL && m->state != AM_DM_CLOSED) {
        dm_close(m, port);   /* close first (D2.7); the request, if any, stays posted (D3.5) */
    }
    return 1;
}

void am_disk_menu_host(am_disk_menu_t *m, am_input_port_t *port, uint8_t fn)
{
    if (m == NULL || fn != AM_PKT_HOST_MENU) {
        return;
    }
    if (m->state == AM_DM_CLOSED) {
        dm_open(m, port);
    } else if (m->state == AM_DM_OPEN) {
        dm_close(m, port);
    }
    /* inserting: ignored (D3.5) */
}

void am_disk_menu_host_step(am_disk_menu_t *m, am_input_port_t *port)
{
    uint32_t o;

    if (m == NULL) {
        return;
    }
    o = m->out;
    if (m->state == AM_DM_CLOSED && DM_SEQ(o) == m->seen) {
        return;   /* the closed path: one load and one compare (N-9) */
    }
    if (m->state == AM_DM_OPEN) {
        dm_resolve_view(m);
    }
    if (DM_SEQ(o) == m->seen) {
        return;
    }
    m->seen = DM_SEQ(o);
    if (m->state == AM_DM_INSERTING && DM_SEQ(o) == DM_SEQ(m->req)) {
        am_dm_outcome_t r = (am_dm_outcome_t)DM_PAYLOAD(o);
        if (r == AM_DM_OUT_ARMED || r == AM_DM_OUT_SAME) {
            dm_close(m, port);   /* D2.6, in the host group */
        } else {
            m->state = AM_DM_OPEN;
            m->status = dm_status_of(r);   /* the cursor stays on the entry asked for */
        }
    }
    /* closed or open: the outcome is consumed only */
}

void am_disk_menu_counters(const am_disk_menu_t *m, am_dm_counters_t *out)
{
    if (out == NULL) {
        return;
    }
    if (m == NULL) {
        memset(out, 0, sizeof *out);
        return;
    }
    out->opens = m->opens;
    out->withheld = m->withheld;
    out->released = m->released;
    out->dropped = m->dropped;
    out->orphan = m->orphan;
}

/* ------------------------------------------------------------ [driver] group */

void am_disk_menu_drv_poll(am_disk_menu_t *m, am_dm_hostview_t *out, int take)
{
    uint32_t r = m->req;

    out->state = m->state;
    out->status = m->status;
    out->awaiting = m->awaiting_view;
    out->cursor = m->cursor;
    out->req_seq = DM_SEQ(r);
    out->req_index_plus1 = DM_PAYLOAD(r);
    out->pending = (uint8_t)(DM_SEQ(r) != (uint16_t)m->taken);
    if (take != 0 && out->pending != 0u) {
        m->taken = DM_SEQ(r);
    }
}

void am_disk_menu_drv_view(am_disk_menu_t *m, const am_dm_view_t *v)
{
    m->view = *v;
    m->view_seq = m->view_seq + 1u;   /* last */
}

void am_disk_menu_drv_outcome(am_disk_menu_t *m, uint16_t req_seq, am_dm_outcome_t o)
{
    m->out = ((uint32_t)req_seq << 16) | (uint32_t)(uint16_t)o;   /* one store */
}

am_dm_outcome_t am_disk_menu_drv_answered(const am_disk_menu_t *m, uint16_t req_seq)
{
    uint32_t o = m->out;

    return (DM_SEQ(o) == req_seq) ? (am_dm_outcome_t)DM_PAYLOAD(o) : AM_DM_OUT_NONE;
}

/* -------------------------------------------------------------- [pure] group */

/* Blank the row. */
static void dm_fill(char out[80])
{
    unsigned i;

    for (i = 0u; i < AM_DM_COLS; i++) {
        out[i] = ' ';
    }
}

static unsigned dm_len(const char *s)
{
    unsigned n = 0u;

    if (s == NULL) {
        return 0u;
    }
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

/* Writes s at cell `at`, at most `room` cells; returns the cell after it. */
static unsigned dm_put(char out[80], unsigned at, const char *s, unsigned room)
{
    unsigned i;

    for (i = 0u; s != NULL && s[i] != '\0' && i < room && at < AM_DM_COLS; i++) {
        out[at++] = s[i];
    }
    return at;
}

/* pre + name + post from cell 0; a name too wide for the row is cut so that the whole row is 80 cells, its last
 * shown cell the substitute (spec 6.1). */
static void dm_put3(char out[80], const char *pre, const char *name, const char *post)
{
    unsigned lp = dm_len(pre), ln = dm_len(name), lq = dm_len(post), at;

    at = dm_put(out, 0u, pre, AM_DM_COLS);
    if (lp + ln + lq <= AM_DM_COLS) {
        at = dm_put(out, at, name, ln);
    } else {
        unsigned room = (lp + lq < AM_DM_COLS) ? AM_DM_COLS - lp - lq : 0u;
        if (room > 0u) {
            at = dm_put(out, at, name, room - 1u);
            out[at++] = (char)AM_DM_CELL_CUT;
        }
    }
    (void)dm_put(out, at, post, AM_DM_COLS);
}

static const char *dm_entry(const am_dm_names_t *n, unsigned index)
{
    if (n == NULL || n->entry == NULL) {
        return "";
    }
    return n->entry(n->ctx, index);
}

/* The name the drive row shows. */
static const char *dm_drive_name(const am_dm_view_t *v, const am_dm_names_t *n)
{
    if (v->drive == AM_DM_DRIVE_FOREIGN) {
        return (n != NULL && n->foreign != NULL) ? n->foreign : "";
    }
    if (v->drive == AM_DM_DRIVE_CATALOGUED && v->count != 0u) {
        return dm_entry(n, v->current);
    }
    return "";
}

static void dm_put_dec_right(char out[80], unsigned last, unsigned a, unsigned b)
{
    char t[16];
    unsigned k = 0u, i;
    unsigned x = b;

    do { t[k++] = (char)('0' + x % 10u); x /= 10u; } while (x != 0u && k < sizeof t);
    t[k++] = '/';
    x = a;
    do { t[k++] = (char)('0' + x % 10u); x /= 10u; } while (x != 0u && k < sizeof t);
    for (i = 0u; i < k && last >= i; i++) {
        out[last - i] = t[i];
    }
}

unsigned am_dm_row_text(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t answered,
                        const am_dm_names_t *n, unsigned row, char out[80])
{
    unsigned count = v->count;
    unsigned cursor;

    dm_fill(out);
    if (hv->awaiting != 0u) {
        cursor = (count == 0u) ? 0u : ((v->place >= count) ? count - 1u : v->place);
    } else {
        cursor = hv->cursor;
    }
    switch (row) {
    case 0u:
        (void)dm_put(out, 0u, " DF0: choose a diskette", AM_DM_COLS);
        dm_put_dec_right(out, 78u, (count == 0u) ? 0u : cursor + 1u, count);
        return AM_DM_ATTR_TEXT;
    case 1u:
        if (v->busy != 0u) {
            dm_put3(out, "DF0: empty - ", dm_entry(n, v->current), " is being inserted");
        } else if (v->drive == AM_DM_DRIVE_CATALOGUED) {
            dm_put3(out, "DF0: ", dm_drive_name(v, n), "");
        } else if (v->drive == AM_DM_DRIVE_FOREIGN) {
            dm_put3(out, "DF0: ", dm_drive_name(v, n), " (not in the catalogue)");
        } else {
            (void)dm_put(out, 0u, "DF0: empty", AM_DM_COLS);
        }
        return AM_DM_ATTR_TEXT;
    case 2u:
    case 13u:
        return AM_DM_ATTR_RULE;
    case 14u: {
        unsigned st = hv->status;
        if (answered != AM_DM_OUT_NONE) {
            st = dm_status_of(answered);   /* ARMED and SAME: blank (C-1) */
        }
        switch (st) {
        case AM_DM_ST_NOCAT:
            (void)dm_put(out, 0u, "no diskette in /aminds/disks", AM_DM_COLS);
            break;
        case AM_DM_ST_INSERTING:
            dm_put3(out, "Inserting ", (hv->req_index_plus1 != 0u) ? dm_entry(n, hv->req_index_plus1 - 1u) : "", "");
            break;
        case AM_DM_ST_REFUSED_PENDING:
            dm_put3(out, "DF0: empty - ", dm_entry(n, v->current), " is being inserted");
            break;
        case AM_DM_ST_REFUSED_EJECT:
            dm_put3(out, "eject refused: ", dm_drive_name(v, n), " stays in");
            break;
        case AM_DM_ST_REFUSED_KEPT:
            (void)dm_put(out, 0u, "kept: not saved to the card", AM_DM_COLS);
            break;
        case AM_DM_ST_EMPTY_LOAD:
            (void)dm_put(out, 0u, "load failed: DF0 is empty", AM_DM_COLS);
            break;
        case AM_DM_ST_EMPTY_ARM:
            (void)dm_put(out, 0u, "swap refused: DF0 is empty", AM_DM_COLS);
            break;
        case AM_DM_ST_REFUSED_HASH:
            (void)dm_put(out, 0u, "this image keeps its diskette", AM_DM_COLS);
            break;
        default:
            break;
        }
        return AM_DM_ATTR_TEXT;
    }
    case 15u:
        (void)dm_put(out, 0u, "Up/Down move  Left/Right page  Return insert  Esc/F12 close", AM_DM_COLS);
        return AM_DM_ATTR_TEXT;
    default:
        if (row >= 3u && row <= 12u) {
            unsigned idx = (cursor / AM_DM_PAGE) * AM_DM_PAGE + (row - 3u);
            if (idx < count) {
                /* R0569 (ADR-0086 A2.3): the two spaces are the cursor margin (AM_DM_NAME_COL cells). A name of up to 78 characters is
                 * drawn whole, as before; a longer one (the catalogue holds names to 255) is cut by spec 6.1's rule, the substitute glyph
                 * its last shown cell, as the drive and status rows are. */
                dm_put3(out, "  ", dm_entry(n, idx), "");
                return (idx == cursor) ? AM_DM_ATTR_BAR : AM_DM_ATTR_TEXT;
            }
        }
        return AM_DM_ATTR_TEXT;
    }
}
