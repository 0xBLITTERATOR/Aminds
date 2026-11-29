/*
 * test_xd_menu.c - R0572 T-XD-KEYS, T-XD-ROWS, T-XD-IDENT (ADR-0086 Amendment A3, RATIFIED 2026-11-25; specs/external_drives_menu.txt
 * 14.1-14.3, sections 2, 3, 5.3; written BEFORE the code: it fails on B's text, docs/gate3/base_fail/).
 *
 * The menu unit (src/hal/rpi4/am_disk_menu.c) compiled WITH AM_EXT_DRIVES, the real input port, and R0569's unit as a pinned reference
 * (ref/am_disk_menu_r0569.c through ref_xd_wrap.c, symbols renamed r0569_*, sha256 pinned). The expectations are literals and an oracle
 * written from the specification's text (sections 2.1-2.7), never from the code.
 */
#include <stdlib.h>
#include <stdio.h>
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"
#include "am_disk_menu.h"
#define DM_WITH_SHA256
#include "dm_test.h"
#include "../../../R0575_Menu_Frame/tests/host/fr_rel.h"   /* R0575 (ADR-0086 A5.4, spec 12.3): the relation of the 78-cell composer to the pinned 80-cell one */

#ifndef R0572_TESTS_DIR
#error "R0572_TESTS_DIR must name releases/R0572_External_Drives_Menu/tests/host"
#endif
#define REF_SHA256 "232c471bf368d2761d90c784ff34f1821aee63986034965b8dd13e372483c142"

/* the reference's types are OFF-shaped (ref_xd_wrap.c compiles without AM_EXT_DRIVES): mirrored here */
typedef struct { uint16_t count; uint16_t place; uint16_t current; uint8_t drive; uint8_t busy; } ref_view_t;
typedef struct { uint8_t state; uint8_t status; uint8_t awaiting; uint16_t cursor; uint16_t req_seq; uint16_t req_index_plus1; uint8_t pending; } ref_hv_t;
unsigned r0569_am_dm_row_text(const ref_hv_t *hv, const ref_view_t *v, am_dm_outcome_t answered, const am_dm_names_t *n, unsigned row, char out[80]);

static am_input_port_t g_port;
static am_disk_menu_t g_m;

static void key(uint8_t code) { am_kbd_event_t e; e.kind = AM_KBD_EV_MAKE; e.code = code; (void)am_disk_menu_filter_key(&g_m, &g_port, e); e.kind = AM_KBD_EV_BREAK; (void)am_disk_menu_filter_key(&g_m, &g_port, e); }
static void f12(void) { am_disk_menu_host(&g_m, &g_port, AM_PKT_HOST_MENU); }
static void step(void) { am_disk_menu_host_step(&g_m, &g_port); }
static void fresh(void) { am_input_port_init(&g_port, NULL, NULL); am_disk_menu_init(&g_m); }
static am_dm_hostview_t poll(int take) { am_dm_hostview_t hv; am_disk_menu_drv_poll(&g_m, &hv, take); return hv; }

/* a view: count entries; `conn` units connected (0 = DF0 only, 1 = DF0+DF1, ...); each unit's place */
static am_dm_view_t mkview(unsigned count, unsigned nconn)
{
    am_dm_view_t v; unsigned k;
    memset(&v, 0, sizeof v);
    v.count = (uint16_t)count; v.drive = AM_DM_DRIVE_EMPTY; v.pend_unit = 0xFFu;
    for (k = 0; k < 4u; k++) { v.u[k].conn = (uint8_t)(k <= nconn); }
    return v;
}
static void put_view(const am_dm_view_t *v) { am_disk_menu_drv_view(&g_m, v); }
static void open_seen(const am_dm_view_t *v) { f12(); put_view(v); step(); }

static char g_names[300][300];
static const char *entry(void *ctx, unsigned i) { (void)ctx; return g_names[i % 300u]; }
static am_dm_names_t g_n = { entry, NULL, "Foreign_power_on.adf" };

/* ============================================================ T-XD-KEYS */
static void t_keys(void)
{
    am_dm_hostview_t hv;
    am_dm_view_t v;
    unsigned k;

    SECTION("T-XD-KEYS: F1-F4 select a tab after the first view only; the codes are the Amiga raw codes 0x50-0x53");
    CHECK(AM_DM_KEY_F1 == 0x50u && AM_DM_KEY_F2 == 0x51u && AM_DM_KEY_F3 == 0x52u && AM_DM_KEY_F4 == 0x53u, "F1-F4 are 0x50-0x53 (AHRM node019B)");
    v = mkview(10, 3);
    v.u[1].place = 3; v.u[2].place = 7; v.u[3].place = 9; v.place = 1;
    fresh(); f12();
    key(AM_DM_KEY_F2); key(AM_DM_KEY_F4);
    CHECK(g_m.tab == 0u, "before the first view F2 and F4 are ignored (awaiting_view)");
    put_view(&v); step();
    CHECK(g_m.awaiting_view == 0u && g_m.cursor == 1u && g_m.tab == 0u, "the first view places the cursor on tab 0's place (1)");
    for (k = 0; k < 4u; k++) {
        key((uint8_t)(AM_DM_KEY_F1 + k));
        CHECK(g_m.tab == k, "F%u selects tab %u", k + 1u, k);
    }
    key(AM_DM_KEY_F3);
    CHECK(g_m.tab == 2u && g_m.cursor == 7u, "F3: tab 2, the cursor re-placed on that unit's place (7)");
    key(AM_DM_KEY_DOWN);
    CHECK(g_m.cursor == 8u, "Down on a connected tab moves the cursor");
    key(AM_DM_KEY_F3);
    CHECK(g_m.tab == 2u && g_m.cursor == 8u, "the same key does nothing (cursor stays 8)");
    key(AM_DM_KEY_F1);
    CHECK(g_m.tab == 0u && g_m.cursor == 1u, "F1: tab 0, the cursor on the view's place (1): no per-tab cursor memory");
    key(AM_DM_KEY_F2); key(AM_DM_KEY_F4);
    CHECK(g_m.tab == 3u && g_m.cursor == 9u, "F4: tab 3's place (9)");

    SECTION("T-XD-KEYS: a place past the count is clamped; an empty catalogue gives cursor 0");
    v = mkview(5, 1); v.u[1].place = 9;
    fresh(); open_seen(&v); key(AM_DM_KEY_F2);
    CHECK(g_m.cursor == 4u, "place 9 of 5 entries: clamped to 4");
    v = mkview(0, 1);
    fresh(); open_seen(&v); key(AM_DM_KEY_F2);
    CHECK(g_m.cursor == 0u && g_m.tab == 1u, "no entries: cursor 0");

    SECTION("T-XD-KEYS: the tab change clears the status (and only the tab change)");
    v = mkview(10, 1);
    fresh(); open_seen(&v);
    g_m.status = AM_DM_ST_REFUSED_KEPT;
    key(AM_DM_KEY_F1);
    CHECK(g_m.status == AM_DM_ST_REFUSED_KEPT, "the same tab: the status is kept");
    key(AM_DM_KEY_F2);
    CHECK(g_m.status == AM_DM_ST_NONE, "a tab change: the status cleared");
    g_m.status = AM_DM_ST_NOCAT;
    key(AM_DM_KEY_DOWN);
    CHECK(g_m.status == AM_DM_ST_NOCAT, "a cursor move keeps it (today's rule)");

    SECTION("T-XD-KEYS: the open resets the tab to 0 every time");
    v = mkview(10, 3);
    fresh(); open_seen(&v); key(AM_DM_KEY_F3); key(AM_DM_KEY_ESC);
    CHECK(g_m.state == AM_DM_CLOSED && g_m.tab == 2u, "closed on tab 2");
    f12();
    CHECK(g_m.state == AM_DM_OPEN && g_m.tab == 0u && g_m.awaiting_view == 1u, "reopened by F12: tab 0");
    put_view(&v); step();
    key(AM_DM_KEY_F4); f12(); f12();
    CHECK(g_m.tab == 0u, "closed by F12 and reopened: tab 0");

    SECTION("T-XD-KEYS: Up/Down/Left/Right/Return on a tab that is not connected change nothing");
    v = mkview(10, 1);
    fresh(); open_seen(&v); key(AM_DM_KEY_F4);
    CHECK(g_m.tab == 3u, "an unconnected tab is selectable (F4 with N = 1)");
    g_m.status = AM_DM_ST_REFUSED_EJECT;
    {
        uint16_t c = g_m.cursor;
        uint32_t r = g_m.req;
        key(AM_DM_KEY_UP); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_LEFT); key(AM_DM_KEY_RIGHT); key(AM_DM_KEY_RETURN);
        CHECK(g_m.cursor == c && g_m.req == r && g_m.state == AM_DM_OPEN && g_m.status == AM_DM_ST_REFUSED_EJECT,
              "cursor, request, state and status unchanged by five keys");
    }
    v = mkview(0, 1);
    fresh(); open_seen(&v); key(AM_DM_KEY_F3); key(AM_DM_KEY_RETURN);
    CHECK(g_m.status == AM_DM_ST_NONE, "Return on an unconnected tab with an empty catalogue: no NOCAT (nothing happens)");
    fresh(); open_seen(&v); key(AM_DM_KEY_RETURN);
    CHECK(g_m.status == AM_DM_ST_NOCAT, "Return on DF0's tab with an empty catalogue: NOCAT as today");
    key(AM_DM_KEY_F2);
    CHECK(g_m.status == AM_DM_ST_NONE, "the tab change cleared NOCAT");
    key(AM_DM_KEY_RETURN);
    CHECK(g_m.status == AM_DM_ST_NOCAT && (g_m.req >> 16) == 0u, "Return on connected DF1 with an empty catalogue: NOCAT again, nothing posted");
    (void)hv;

    SECTION("T-XD-KEYS: the request word carries the tab's unit and the cursor's entry, in one store");
    v = mkview(10, 3);
    for (k = 0; k < 4u; k++) {
        fresh(); open_seen(&v);
        key((uint8_t)(AM_DM_KEY_F1 + k)); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_DOWN);
        { unsigned want_c = (k == 0u ? 0u : 0u) + 2u; key(AM_DM_KEY_RETURN);
          CHECK(g_m.state == AM_DM_INSERTING && g_m.status == AM_DM_ST_INSERTING, "tab %u: Return posts", k);
          CHECK(g_m.req == (((uint32_t)1u << 16) | ((uint32_t)k << 14) | (want_c + 1u)), "tab %u: req = (1 << 16) | (%u << 14) | 3 (got 0x%08x)", k, k, (unsigned)g_m.req);
          hv = poll(0);
          CHECK(hv.pending && hv.req_seq == 1u && hv.req_unit == k && hv.req_index_plus1 == want_c + 1u && hv.tab == k, "tab %u: drv_poll reads unit, index and tab", k); }
    }
    fresh(); open_seen(&v); key(AM_DM_KEY_RETURN);
    CHECK(g_m.req == (((uint32_t)1u << 16) | 1u), "unit 0: the request word is bit-identical to R0564's: (seq << 16) | (index + 1)");
    {
        static const unsigned cs[] = { 0, 1, 9, 100, 255 };
        for (k = 0; k < 5u; k++) {
            am_dm_view_t w = mkview(256, 0);
            w.place = (uint16_t)cs[k];
            fresh(); open_seen(&w); key(AM_DM_KEY_RETURN);
            CHECK(g_m.req == (((uint32_t)1u << 16) | (cs[k] + 1u)), "unit 0, entry %u: the word equals R0564's", cs[k]);
        }
    }
    {   /* DF3, entry 255: the unit bits and the 9-bit index do not overlap */
        am_dm_view_t w = mkview(256, 3);
        w.u[3].place = 255;
        fresh(); open_seen(&w); key(AM_DM_KEY_F4); key(AM_DM_KEY_RETURN);
        CHECK(g_m.req == (((uint32_t)1u << 16) | (3u << 14) | 256u), "DF3, entry 255: 0x%08x", (unsigned)g_m.req);
        hv = poll(1);
        CHECK(hv.req_unit == 3u && hv.req_index_plus1 == 256u, "read back: unit 3, index + 1 = 256");
    }

    SECTION("T-XD-KEYS: no key while INSERTING changes the tab (F1-F4 ignored); a second Return is not posted");
    v = mkview(10, 3);
    fresh(); open_seen(&v); key(AM_DM_KEY_F2); key(AM_DM_KEY_RETURN);
    key(AM_DM_KEY_F3); key(AM_DM_KEY_F1);
    CHECK(g_m.state == AM_DM_INSERTING && g_m.tab == 1u, "inserting: F3, F1 ignored (tab stays 1)");
    hv = poll(1);
    key(AM_DM_KEY_F4);
    CHECK(g_m.tab == 1u, "after the take, still inserting: F4 ignored");

    SECTION("T-XD-KEYS: with the menu CLOSED F1-F4 pass to the guest (the filter's identity for a MAKE)");
    fresh();
    for (k = 0; k < 4u; k++) {
        am_kbd_event_t e; int r;
        e.kind = AM_KBD_EV_MAKE; e.code = (uint8_t)(AM_DM_KEY_F1 + k);
        r = am_disk_menu_filter_key(&g_m, &g_port, e);
        CHECK(r == 1 && g_m.tab == 0u && g_m.withheld == 0u, "closed: F%u returns 1, no tab, nothing withheld", k + 1u);
    }
    SECTION("T-XD-KEYS: while OPEN no key reaches the guest (the filter returns 0 for F1-F4 too)");
    v = mkview(10, 3);
    fresh(); open_seen(&v);
    for (k = 0; k < 4u; k++) {
        am_kbd_event_t e; int r;
        e.kind = AM_KBD_EV_MAKE; e.code = (uint8_t)(AM_DM_KEY_F1 + k);
        r = am_disk_menu_filter_key(&g_m, &g_port, e);
        CHECK(r == 0, "open: the MAKE of F%u is withheld", k + 1u);
        e.kind = AM_KBD_EV_BREAK;
        r = am_disk_menu_filter_key(&g_m, &g_port, e);
        CHECK(r == 0, "open: the BREAK of F%u is withheld", k + 1u);
    }
    key(AM_DM_KEY_ESC);
    {   /* F2 held when the menu closes: its later BREAK is dropped (a key the guest never saw) */
        am_kbd_event_t e; int r; uint32_t d0;
        fresh(); open_seen(&v);
        e.kind = AM_KBD_EV_MAKE; e.code = AM_DM_KEY_F2; (void)am_disk_menu_filter_key(&g_m, &g_port, e);
        key(AM_DM_KEY_ESC);
        d0 = g_m.dropped;
        e.kind = AM_KBD_EV_BREAK; r = am_disk_menu_filter_key(&g_m, &g_port, e);
        CHECK(r == 0 && g_m.dropped == d0 + 1u, "F2 held through the close: its BREAK is dropped (dropped %u -> %u)", d0, g_m.dropped);
    }

    SECTION("T-XD-KEYS: owner tags - a [driver] member is never written by the host group");
    v = mkview(10, 3);
    fresh(); open_seen(&v);
    {
        am_dm_view_t vs = g_m.view; uint32_t vq = g_m.view_seq, tk = g_m.taken, ou = g_m.out;
        key(AM_DM_KEY_F2); key(AM_DM_KEY_DOWN); key(AM_DM_KEY_RETURN); step();
        f12();
        CHECK(memcmp(&vs, &g_m.view, sizeof vs) == 0 && vq == g_m.view_seq && tk == g_m.taken && ou == g_m.out,
              "view, view_seq, taken and out are unchanged by the host group's keys, step and F12");
    }

    SECTION("T-XD-KEYS: the outcome word (seq << 16) | (aux << 8) | outcome, in one store; unit 0's equals R0564's");
    fresh();
    am_disk_menu_drv_outcome(&g_m, 7u, AM_DM_OUT_REFUSED_PENDING, 2u);
    CHECK(g_m.out == ((7u << 16) | (2u << 8) | (uint32_t)AM_DM_OUT_REFUSED_PENDING), "aux 2 in bits 8-15 (got 0x%08x)", (unsigned)g_m.out);
    {
        unsigned aux = 99u;
        CHECK(am_disk_menu_drv_answered(&g_m, 7u, &aux) == AM_DM_OUT_REFUSED_PENDING && aux == 2u, "answered returns the outcome and aux");
        aux = 99u;
        CHECK(am_disk_menu_drv_answered(&g_m, 6u, &aux) == AM_DM_OUT_NONE && aux == 0u, "another seq: NONE, aux 0");
    }
    am_disk_menu_drv_outcome(&g_m, 3u, AM_DM_OUT_ARMED, 0u);
    CHECK(g_m.out == ((3u << 16) | (uint32_t)AM_DM_OUT_ARMED), "aux 0: the word is R0564's (seq << 16) | outcome");
    CHECK(AM_DM_OUT_REFUSED_HASH == 8 && AM_DM_OUT_REFUSED_INDRIVE == 9 && AM_DM_OUT_REFUSED_IDENT == 10, "the new outcomes are 9 and 10; the existing values do not move");
    {
        static const am_dm_outcome_t os[2] = { AM_DM_OUT_REFUSED_INDRIVE, AM_DM_OUT_REFUSED_IDENT };
        static const uint8_t sts[2] = { AM_DM_ST_REFUSED_INDRIVE, AM_DM_ST_REFUSED_IDENT };
        v = mkview(10, 3);
        for (k = 0; k < 2u; k++) {
            fresh(); open_seen(&v); key(AM_DM_KEY_F3); key(AM_DM_KEY_RETURN);
            hv = poll(1);
            am_disk_menu_drv_outcome(&g_m, hv.req_seq, os[k], 1u);
            step();
            CHECK(g_m.state == AM_DM_OPEN && g_m.status == sts[k] && g_m.tab == 2u, "outcome %d: open again with its status, the tab kept", (int)os[k]);
        }
    }
}

/* ============================================================ the oracle (the spec's 2.1-2.7) */
/* R0575 (ADR-0086 A5.4): the grid is XW = AM_DM_COLS = 78 cells; this file's width was the literal 80. Each amended line carries its old text. */
#define XW 78u
static void put(char *o, unsigned at, const char *s) { unsigned i; for (i = 0; s[i] != '\0' && at + i < XW; i++) o[at + i] = s[i]; }   /* was at + i < 80u */
static void put3(char *o, const char *pre, const char *name, const char *post)
{
    unsigned lp = (unsigned)strlen(pre), ln = (unsigned)strlen(name), lq = (unsigned)strlen(post), at;
    put(o, 0, pre); at = lp;
    if (lp + ln + lq <= XW) { put(o, at, name); at += ln; }   /* was <= 80u */
    else {
        unsigned room = (lp + lq < XW) ? XW - lp - lq : 0u, i;   /* was 80u */
        if (room > 0u) { for (i = 0; i + 1u < room; i++) o[at++] = name[i]; o[at++] = (char)AM_DM_CELL_CUT; }
    }
    put(o, at, post);
}
static const char *drive_name(const am_dm_view_t *v, unsigned u)
{
    if (u == 0u) {
        if (v->drive == AM_DM_DRIVE_FOREIGN) return g_n.foreign;
        if (v->drive == AM_DM_DRIVE_CATALOGUED && v->count != 0u) return entry(NULL, v->current);
        return "";
    }
    if (v->u[u].drive == AM_DM_DRIVE_CATALOGUED && v->count != 0u) return entry(NULL, v->u[u].idx);
    return "";
}
/* the entry held by connected unit j, or -1 */
static int held_by(const am_dm_view_t *v, unsigned idx, unsigned except)
{
    unsigned j;
    for (j = 0; j < 4u; j++) {
        unsigned held;
        if (j == except || !v->u[j].conn) continue;
        if (j == 0u) { if (v->drive == AM_DM_DRIVE_CATALOGUED && v->current == idx) return 0; continue; }
        held = (v->u[j].drive == AM_DM_DRIVE_CATALOGUED && v->u[j].idx == idx);
        if (held) return (int)j;
    }
    return -1;
}
static unsigned oracle(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, unsigned aux, unsigned row, char out[80], unsigned span[2])
{
    unsigned count = v->count, cursor, t = hv->tab, attr = AM_DM_ATTR_TEXT, k;
    int conn_t = (t == 0u) ? 1 : v->u[t].conn;
    char tmp[64];
    memset(out, ' ', 80); span[0] = span[1] = 0u;
    cursor = hv->awaiting ? ((count == 0u) ? 0u : (v->place >= count ? count - 1u : v->place)) : hv->cursor;
    switch (row) {
    case 0u:
        for (k = 0; k < 4u; k++) {
            unsigned b = 11u * k; int c = (k == 0u) ? 1 : v->u[k].conn;
            out[b + 1] = 'F'; out[b + 2] = (char)('1' + k); out[b + 4] = 'D'; out[b + 5] = 'F'; out[b + 6] = (char)('0' + k);
            if (c) { unsigned f = (k == 0u) ? v->u[0].light : v->u[k].light; out[b + 8] = (char)(0x01u + 2u * f); out[b + 9] = (char)(0x02u + 2u * f); }
        }
        if (conn_t) {
            unsigned n = (count == 0u) ? 0u : cursor + 1u, d = 0, x; char s[16];
            snprintf(s, sizeof s, "%u/%u", n, count);
            for (x = 0; s[x]; x++) d++;
            for (x = 0; x < d; x++) out[XW - 2u - (d - 1u - x)] = s[x];   /* was out[78u - ...]: the count ends at cell 76 */
        }
        span[0] = 11u * t; span[1] = 11u * t + 11u;
        return AM_DM_ATTR_TEXT;
    case 1u:
        if (!conn_t) { snprintf(tmp, sizeof tmp, "DF%u: not connected (/aminds/drives.txt, then restart)", t); put(out, 0, tmp); return attr; }
        snprintf(tmp, sizeof tmp, "DF%u: ", t);
        if (t == 0u ? (v->busy && (v->pend_unit == 0u || v->pend_unit > 3u)) : (v->pend_unit == t)) {
            snprintf(tmp, sizeof tmp, "DF%u: empty - ", t); put3(out, tmp, (t == 0u) ? entry(NULL, v->current) : entry(NULL, v->u[t].idx), " is being inserted");
        } else if ((t == 0u ? v->drive : v->u[t].drive) == AM_DM_DRIVE_CATALOGUED) put3(out, tmp, drive_name(v, t), "");
        else if (t == 0u && v->drive == AM_DM_DRIVE_FOREIGN) put3(out, tmp, drive_name(v, 0), " (not in the catalogue)");
        else { snprintf(tmp, sizeof tmp, "DF%u: empty", t); put(out, 0, tmp); }
        return attr;
    case 2u: case 13u: return AM_DM_ATTR_RULE;
    case 14u: {
        unsigned st = hv->status, ru = hv->req_unit;
        const char *rq = (hv->req_index_plus1 != 0u) ? entry(NULL, hv->req_index_plus1 - 1u) : "";
        if (ans != AM_DM_OUT_NONE) {
            switch (ans) {
            case AM_DM_OUT_REFUSED_PENDING: st = AM_DM_ST_REFUSED_PENDING; break; case AM_DM_OUT_REFUSED_EJECT: st = AM_DM_ST_REFUSED_EJECT; break;
            case AM_DM_OUT_REFUSED_KEPT: st = AM_DM_ST_REFUSED_KEPT; break; case AM_DM_OUT_EMPTY_LOAD: st = AM_DM_ST_EMPTY_LOAD; break;
            case AM_DM_OUT_EMPTY_ARM: st = AM_DM_ST_EMPTY_ARM; break; case AM_DM_OUT_REFUSED_HASH: st = AM_DM_ST_REFUSED_HASH; break;
            case AM_DM_OUT_REFUSED_INDRIVE: st = AM_DM_ST_REFUSED_INDRIVE; break; case AM_DM_OUT_REFUSED_IDENT: st = AM_DM_ST_REFUSED_IDENT; break;
            default: st = AM_DM_ST_NONE; break;
            }
        }
        if (st != AM_DM_ST_NONE && st != AM_DM_ST_NOCAT && st != AM_DM_ST_INSERTING && ru != t) return attr;   /* 2.6: a refusal only on its own tab */
        switch (st) {
        case AM_DM_ST_NOCAT: put(out, 0, "no diskette in /aminds/disks"); break;
        case AM_DM_ST_INSERTING: put3(out, "Inserting ", rq, ""); break;
        case AM_DM_ST_REFUSED_PENDING: snprintf(tmp, sizeof tmp, "DF%u: empty - ", aux); put3(out, tmp, (aux == 0u) ? entry(NULL, v->current) : entry(NULL, v->u[aux & 3u].idx), " is being inserted"); break;
        case AM_DM_ST_REFUSED_EJECT: put3(out, "eject refused: ", drive_name(v, ru), " stays in"); break;
        case AM_DM_ST_REFUSED_KEPT: put(out, 0, "kept: not saved to the card"); break;
        case AM_DM_ST_EMPTY_LOAD: snprintf(tmp, sizeof tmp, "load failed: DF%u is empty", ru); put(out, 0, tmp); break;
        case AM_DM_ST_EMPTY_ARM: snprintf(tmp, sizeof tmp, "swap refused: DF%u is empty", ru); put(out, 0, tmp); break;
        case AM_DM_ST_REFUSED_HASH: put(out, 0, "this image keeps its diskette"); break;
        case AM_DM_ST_REFUSED_INDRIVE: snprintf(tmp, sizeof tmp, " is in DF%u", aux); put3(out, "", rq, tmp); break;
        case AM_DM_ST_REFUSED_IDENT: put3(out, "cannot read ", rq, " on the card"); break;
        default: break;
        }
        return attr; }
    case 15u:
        put(out, 0, "F1-F4 drive  Up/Down move  Left/Right page  Return insert  Esc/F12 close");
        return attr;
    default:
        if (row >= 3u && row <= 12u && conn_t) {
            unsigned idx = (cursor / 10u) * 10u + (row - 3u);
            if (idx < count) {
                char mk[32] = "";
                int j = held_by(v, idx, t);
                if (j >= 0) snprintf(mk, sizeof mk, "  (in DF%d)", j);
                put3(out, "  ", entry(NULL, idx), mk);
                return (idx == cursor) ? AM_DM_ATTR_BAR : AM_DM_ATTR_TEXT;
            }
        }
        return attr;
    }
}

static unsigned comp(const am_dm_hostview_t *hv, const am_dm_view_t *v, am_dm_outcome_t ans, unsigned aux, unsigned row, char out[80], unsigned span[2])
{
    am_dm_span_t sp; unsigned a;
    sp.c0 = 0xEEu; sp.c1 = 0xEEu;
    memset(out, ' ', 80);   /* R0575: the composer writes 78 cells; cells 78 and 79 stay blank, asserted by every 80-cell comparison below */
    a = am_dm_row_text(hv, v, ans, aux, &g_n, row, out, &sp);
    span[0] = sp.c0; span[1] = sp.c1;
    return a;
}
static void mkname(char *d, unsigned idx, unsigned L)
{
    unsigned k;
    for (k = 0; k < L; k++) { unsigned c = 0x21u + ((k * 5u + idx * 11u + L) % 90u); if (c == 0x7Fu) c = 0x41u; d[k] = (char)c; }
    d[L] = '\0';
}
static void show(const char *what, unsigned row, const char *a, const char *b)
{
    char x[81], y[81]; memcpy(x, a, 80); x[80] = 0; memcpy(y, b, 80); y[80] = 0;
    for (unsigned i = 0; i < 80; i++) { if ((unsigned char)x[i] < 0x20u) x[i] = '~'; if ((unsigned char)y[i] < 0x20u) y[i] = '~'; }
    printf("    %s row %u:\n      got '%s'\n      want '%s'\n", what, row, x, y);
}

/* ============================================================ T-XD-ROWS */
static void t_rows(void)
{
    am_dm_hostview_t hv; am_dm_view_t v;
    char got[80], want[80];
    unsigned gs[2], ws[2], r, k, i, ga, wa;
    unsigned bad = 0;

    SECTION("T-XD-ROWS: the tab row, literal (spec 2.1): every selected tab, the light forms 0x01-0x06, unconnected '  '");
    memset(&hv, 0, sizeof hv); v = mkview(12, 2);
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    hv.state = AM_DM_OPEN; hv.cursor = 4;
    v.u[0].light = 0; v.u[1].light = 1; v.u[2].light = 2;
    for (k = 0; k < 4u; k++) {
        static const char expect[] = { 1 };   /* silence unused */
        (void)expect;
        hv.tab = (uint8_t)k;
        ga = comp(&hv, &v, AM_DM_OUT_NONE, 0, 0, got, gs);
        CHECK(ga == AM_DM_ATTR_TEXT && gs[0] == 11u * k && gs[1] == 11u * k + 11u, "tab %u: row 0 TEXT, span [%u, %u)", k, 11u * k, 11u * k + 11u);
        CHECK(memcmp(got, " F1 DF0 \x01\x02  F2 DF1 \x03\x04  F3 DF2 \x05\x06  F4 DF3    ", 44) == 0, "tab %u: the 44 cells of the tab row (OFF, LIT, WRITE, unconnected)", k);
        CHECK(memcmp(got + 44, "                                ", 28) == 0, "cells 44..71 blank");
    }
    hv.tab = 0;
    ga = comp(&hv, &v, AM_DM_OUT_NONE, 0, 0, got, gs);
    CHECK(memcmp(got + 70, "   5/12", 7) == 0 && got[77] == ' ' && got[78] == ' ' && got[79] == ' ', "the position 5/12 ends at cell 76 for the selected connected tab ('%.8s')", got + 70);   /* was got + 72, cell 78 */
    hv.tab = 3;
    ga = comp(&hv, &v, AM_DM_OUT_NONE, 0, 0, got, gs);
    CHECK(memcmp(got + 44, "                                ", 28) == 0, "an unconnected selected tab: no position (cells 44..71 blank); 72..79:");
    for (i = 72; i < 80u; i++) CHECK(got[i] == ' ', "cell %u blank for an unconnected selected tab", i);
    {
        am_dm_view_t e = mkview(0, 0); hv.tab = 0; hv.awaiting = 0; hv.cursor = 0;
        ga = comp(&hv, &e, AM_DM_OUT_NONE, 0, 0, got, gs);
        CHECK(memcmp(got + 74, "0/0", 3) == 0 && got[76] == '0', "an empty catalogue: 0/0 ending at cell 76");   /* was got + 76 / got[78] */
        {
            am_dm_view_t b = mkview(256, 0); hv.cursor = 255;
            ga = comp(&hv, &b, AM_DM_OUT_NONE, 0, 0, got, gs);
            CHECK(memcmp(got + 70, "256/256", 7) == 0 && got[77] == ' ' && got[79] == ' ', "256/256 in cells 70..76");   /* was cells 72..78 */
        }
    }

    SECTION("T-XD-ROWS: every drive row (spec 2.3), literal");
    v = mkview(12, 3);
    v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 2;
    v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 5; v.u[2].drive = AM_DM_DRIVE_EMPTY;
    memset(&hv, 0, sizeof hv); hv.state = AM_DM_OPEN;
    hv.tab = 0; (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);       CHECK(memcmp(got, "DF0: Disk_002.adf", 17) == 0 && got[17] == ' ', "DF0 catalogued");
    hv.tab = 1; (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);       CHECK(memcmp(got, "DF1: Disk_005.adf", 17) == 0 && got[17] == ' ', "DF1 catalogued");
    hv.tab = 2; (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);       CHECK(memcmp(got, "DF2: empty", 10) == 0 && got[10] == ' ', "DF2 empty");
    hv.tab = 3; v.u[3].conn = 0;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);                   CHECK(memcmp(got, "DF3: not connected (/aminds/drives.txt, then restart)", 53) == 0 && got[53] == ' ', "DF3 not connected (53 cells)");
    v.drive = AM_DM_DRIVE_FOREIGN; hv.tab = 0;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);                   CHECK(memcmp(got, "DF0: Foreign_power_on.adf (not in the catalogue)", 48) == 0, "DF0 FOREIGN");
    v.drive = AM_DM_DRIVE_CATALOGUED; v.busy = 1; hv.tab = 0;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);                   CHECK(memcmp(got, "DF0: empty - Disk_002.adf is being inserted", 43) == 0, "DF0 incoming");
    v.busy = 0; v.pend_unit = 1; hv.tab = 1;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);                   CHECK(memcmp(got, "DF1: empty - Disk_005.adf is being inserted", 43) == 0, "DF1 incoming (pend_unit == 1)");
    hv.tab = 0;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 1, got, gs);                   CHECK(memcmp(got, "DF0: Disk_002.adf", 17) == 0, "pend_unit 1 does not blank DF0's row");

    SECTION("T-XD-ROWS: the \"(in DFk)\" mark (spec 2.5), literal");
    v = mkview(12, 3);
    v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 2;
    v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 5;
    v.u[2].drive = AM_DM_DRIVE_CATALOGUED; v.u[2].idx = 7; v.pend_unit = 2;
    memset(&hv, 0, sizeof hv); hv.state = AM_DM_OPEN; hv.cursor = 0;
    hv.tab = 0;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 2, got, gs);  CHECK(memcmp(got, "  Disk_002.adf", 14) == 0 && got[14] == ' ', "DF0's own entry carries no mark on DF0's tab");
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 5, got, gs);  CHECK(memcmp(got, "  Disk_005.adf  (in DF1)", 24) == 0, "DF1's entry on DF0's tab: '  (in DF1)' (10 cells after the name)");
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 7, got, gs);  CHECK(memcmp(got, "  Disk_007.adf  (in DF2)", 24) == 0, "the incoming diskette of DF2's interval is marked");
    hv.tab = 1;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 5, got, gs);  CHECK(memcmp(got, "  Disk_005.adf", 14) == 0 && got[14] == ' ', "DF1's own entry carries no mark on DF1's tab");
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 2, got, gs);  CHECK(memcmp(got, "  Disk_002.adf  (in DF0)", 24) == 0, "DF0's entry on DF1's tab: '(in DF0)'");
    v.drive = AM_DM_DRIVE_FOREIGN; v.current = 2;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 2, got, gs);  CHECK(memcmp(got, "  Disk_002.adf", 14) == 0 && got[14] == ' ', "a FOREIGN DF0 holds no entry: nothing is marked '(in DF0)'");
    hv.tab = 3; v.u[3].conn = 0;
    for (r = 3; r <= 12u; r++) { ga = comp(&hv, &v, AM_DM_OUT_NONE, 0, r, got, gs); CHECK(ga == AM_DM_ATTR_TEXT && memcmp(got, "                                                                                ", 80) == 0, "an unconnected tab: row %u blank, TEXT, no bar", r); }

    SECTION("T-XD-ROWS: the cut, with and without the mark (substitute the last name cell, the mark kept)");
    v = mkview(12, 1);
    v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 4;
    memset(&hv, 0, sizeof hv); hv.state = AM_DM_OPEN; hv.cursor = 0; hv.tab = 0;
    mkname(g_names[4], 4, 100);
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 4, got, gs);
    CHECK(memcmp(got, "  ", 2) == 0 && memcmp(got + 2, g_names[4], (size_t)XW - 2 - 10 - 1) == 0 && (unsigned char)got[67] == 0x7Fu && memcmp(got + 68, "  (in DF1)", 10) == 0,
          "a 100-char name with the mark: 65 name cells, the substitute at cell 67, the mark at 68..77");   /* was 67 cells, cell 69, 70..79 */
    v.u[1].drive = AM_DM_DRIVE_EMPTY;
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 3 + 4, got, gs);
    CHECK(memcmp(got + 2, g_names[4], 75) == 0 && (unsigned char)got[77] == 0x7Fu, "without the mark: 75 name cells, the substitute at cell 77 (R0569's cut at 78 cells)");   /* was 77 cells, cell 79 */
    snprintf(g_names[4], sizeof g_names[4], "Disk_004.adf");

    SECTION("T-XD-ROWS: every status text of 2.6 (literal), on the request's tab, and blank elsewhere");
    v = mkview(12, 3);
    v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 1;
    v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 6; v.u[2].drive = AM_DM_DRIVE_EMPTY;
    memset(&hv, 0, sizeof hv); hv.state = AM_DM_OPEN; hv.req_index_plus1 = 9u; hv.req_seq = 1;
    {
        static const struct { am_dm_outcome_t o; unsigned ru, aux; const char *u0, *u1; } T[] = {
            { AM_DM_OUT_REFUSED_EJECT, 0, 0, "eject refused: Disk_001.adf stays in", NULL },
            { AM_DM_OUT_REFUSED_EJECT, 1, 0, NULL, "eject refused: Disk_006.adf stays in" },
            { AM_DM_OUT_REFUSED_KEPT, 1, 0, NULL, "kept: not saved to the card" },
            { AM_DM_OUT_EMPTY_LOAD, 0, 0, "load failed: DF0 is empty", NULL },
            { AM_DM_OUT_EMPTY_LOAD, 1, 0, NULL, "load failed: DF1 is empty" },
            { AM_DM_OUT_EMPTY_ARM, 1, 0, NULL, "swap refused: DF1 is empty" },
            { AM_DM_OUT_REFUSED_HASH, 1, 0, NULL, "this image keeps its diskette" },
            { AM_DM_OUT_REFUSED_PENDING, 1, 0, NULL, "DF0: empty - Disk_001.adf is being inserted" },
            { AM_DM_OUT_REFUSED_PENDING, 0, 1, "DF1: empty - Disk_006.adf is being inserted", NULL },
            { AM_DM_OUT_REFUSED_INDRIVE, 1, 0, NULL, "Disk_008.adf is in DF0" },
            { AM_DM_OUT_REFUSED_INDRIVE, 0, 1, "Disk_008.adf is in DF1", NULL },
            { AM_DM_OUT_REFUSED_IDENT, 1, 0, NULL, "cannot read Disk_008.adf on the card" },
            { AM_DM_OUT_REFUSED_IDENT, 0, 0, "cannot read Disk_008.adf on the card", NULL },
        };
        for (i = 0; i < sizeof T / sizeof T[0]; i++) {
            const char *want_s = T[i].ru == 0u ? T[i].u0 : T[i].u1;
            unsigned t;
            hv.req_unit = (uint8_t)T[i].ru;
            for (t = 0; t < 3u; t++) {
                hv.tab = (uint8_t)t;
                ga = comp(&hv, &v, T[i].o, T[i].aux, 14, got, gs);
                if (t == T[i].ru) { CHECK(ga == AM_DM_ATTR_TEXT && memcmp(got, want_s, strlen(want_s)) == 0 && got[strlen(want_s)] == ' ', "outcome %d unit %u aux %u on its tab: '%s' (got '%.50s')", (int)T[i].o, T[i].ru, T[i].aux, want_s, got); }
                else { CHECK(memcmp(got, "                                                                                ", 80) == 0, "outcome %d unit %u: blank on tab %u", (int)T[i].o, T[i].ru, t); }
            }
        }
        hv.tab = 2; hv.status = AM_DM_ST_NOCAT; hv.req_unit = 0;
        (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 14, got, gs);
        CHECK(memcmp(got, "no diskette in /aminds/disks", 28) == 0, "NOCAT is tab-independent");
        hv.status = AM_DM_ST_INSERTING; hv.req_unit = 1; hv.tab = 0;
        (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 14, got, gs);
        CHECK(memcmp(got, "Inserting Disk_008.adf", 22) == 0, "INSERTING names the entry requested, on any tab");
        (void)comp(&hv, &v, AM_DM_OUT_ARMED, 0, 14, got, gs);
        CHECK(memcmp(got, "                                                                                ", 80) == 0, "ARMED answers: a blank row (C-1)");
        (void)comp(&hv, &v, AM_DM_OUT_SAME, 0, 14, got, gs);
        CHECK(memcmp(got, "                                                                                ", 80) == 0, "SAME answers: a blank row");
    }

    SECTION("T-XD-ROWS: the help row, 72 cells (spec 2.7)");
    memset(&hv, 0, sizeof hv); v = mkview(3, 0);
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 15, got, gs);
    CHECK(memcmp(got, "F1-F4 drive  Up/Down move  Left/Right page  Return insert  Esc/F12 close", 72) == 0 && memcmp(got + 72, "        ", 8) == 0, "the help row (72 cells)");

    SECTION("T-XD-ROWS: rows 2 and 13 are separators; the span is (0, 0) on every row but row 0");
    for (r = 1; r < 16u; r++) { ga = comp(&hv, &v, AM_DM_OUT_NONE, 0, r, got, gs); CHECK(gs[0] == 0u && gs[1] == 0u, "row %u: span (0, 0)", r); if (r == 2u || r == 13u) CHECK(ga == AM_DM_ATTR_RULE, "row %u RULE", r); }

    SECTION("T-XD-ROWS: the tab change clears the status end to end (real dm_key, then the composer)");
    v = mkview(10, 3); v.u[1].drive = AM_DM_DRIVE_CATALOGUED; v.u[1].idx = 3;
    fresh(); open_seen(&v); key(AM_DM_KEY_F2);
    key(AM_DM_KEY_RETURN);
    { am_dm_hostview_t h2 = poll(1); am_disk_menu_drv_outcome(&g_m, h2.req_seq, AM_DM_OUT_REFUSED_KEPT, 0u); step(); }
    CHECK(g_m.status == AM_DM_ST_REFUSED_KEPT, "the refusal's status is on the host half");
    key(AM_DM_KEY_F3);
    hv = poll(0);
    (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 14, got, gs);
    CHECK(memcmp(got, "                                                                                ", 80) == 0, "after the tab change the status row is blank");

    SECTION("T-XD-ROWS: fuzz - 1,000 seeded random states, every row exactly 80 cells and equal to the oracle");
    srand(572u);
    for (i = 0; i < 1000u; i++) {
        am_dm_outcome_t ans; unsigned aux;
        unsigned nc = (unsigned)(rand() % 4), cnt = (unsigned)(rand() % 14);
        static const am_dm_outcome_t outs[] = { AM_DM_OUT_NONE, AM_DM_OUT_ARMED, AM_DM_OUT_SAME, AM_DM_OUT_REFUSED_PENDING, AM_DM_OUT_REFUSED_EJECT,
            AM_DM_OUT_REFUSED_KEPT, AM_DM_OUT_EMPTY_LOAD, AM_DM_OUT_EMPTY_ARM, AM_DM_OUT_REFUSED_HASH, AM_DM_OUT_REFUSED_INDRIVE, AM_DM_OUT_REFUSED_IDENT };
        v = mkview(cnt, nc);
        v.drive = (uint8_t)(rand() % 3); v.current = (uint16_t)(cnt ? rand() % cnt : 0); v.busy = (uint8_t)(rand() % 2); v.place = (uint16_t)(cnt ? rand() % cnt : 0);
        v.pend_unit = (uint8_t)(rand() % 5 == 0 ? 0xFFu : (unsigned)(rand() % 4));
        for (k = 0; k < 4u; k++) { v.u[k].light = (uint8_t)(rand() % 3); v.u[k].idx = (uint16_t)(cnt ? rand() % cnt : 0); v.u[k].place = v.u[k].idx; v.u[k].drive = (uint8_t)(k ? rand() % 2 : 0); }
        memset(&hv, 0, sizeof hv);
        hv.state = (uint8_t)(1 + rand() % 2); hv.tab = (uint8_t)(rand() % 4); hv.req_unit = (uint8_t)(rand() % 4); hv.awaiting = (uint8_t)(rand() % 2);
        hv.cursor = (uint16_t)(cnt ? rand() % cnt : 0); hv.status = (uint8_t)(rand() % 3 == 0 ? AM_DM_ST_NONE : rand() % 12);
        if (hv.status > AM_DM_ST_REFUSED_IDENT) hv.status = AM_DM_ST_NONE;
        hv.req_index_plus1 = (uint16_t)(cnt ? 1 + rand() % cnt : 0);
        ans = outs[rand() % (sizeof outs / sizeof outs[0])]; aux = (unsigned)(rand() % 4);
        if (ans != AM_DM_OUT_REFUSED_PENDING && ans != AM_DM_OUT_REFUSED_INDRIVE) aux = 0;
        for (r = 0; r < 16u; r++) {
            ga = comp(&hv, &v, ans, aux, r, got, gs);
            wa = oracle(&hv, &v, ans, aux, r, want, ws);
            if (ga != wa || memcmp(got, want, 80) != 0 || gs[0] != ws[0] || gs[1] != ws[1]) {
                if (bad++ < 3u) { printf("  fuzz %u tab %u ru %u st %u ans %d aux %u: attr %u/%u span %u,%u/%u,%u\n", i, hv.tab, hv.req_unit, hv.status, (int)ans, aux, ga, wa, gs[0], gs[1], ws[0], ws[1]); show("composer vs oracle", r, got, want); }
            }
        }
    }
    CHECK(bad == 0u, "all 1,000 x 16 rows equal the oracle (%u differ)", bad);
}

/* ============================================================ T-XD-IDENT */
static void t_ident(void)
{
    static const unsigned lens[] = { 0, 1, 2, 12, 40, 63, 64, 76, 77, 78, 79, 80, 100, 200, 255 };
    static const am_dm_outcome_t outs[] = { AM_DM_OUT_NONE, AM_DM_OUT_ARMED, AM_DM_OUT_SAME, AM_DM_OUT_REFUSED_PENDING, AM_DM_OUT_REFUSED_EJECT,
        AM_DM_OUT_REFUSED_KEPT, AM_DM_OUT_EMPTY_LOAD, AM_DM_OUT_EMPTY_ARM, AM_DM_OUT_REFUSED_HASH };
    unsigned li, di, st, oi, r, busy, aw, cur, bad = 0, n = 0;
    SECTION("T-XD-IDENT: rows 1-14 of tab DF0 with an empty other-tab view equal R0569's composer cell for cell (the declared differences excepted)");
    CHECK(dm_file_sha256_is(R0572_TESTS_DIR "/ref/am_disk_menu_r0569.c", REF_SHA256), "the pinned copy of R0569's am_disk_menu.c");
    /* R0575 (ADR-0086 A5.4, spec 13.1): the pinned composer includes "am_disk_menu.h", which resolved to the LIVE header; after A5 that would compose at 78 cells and make this identity vacuous. The header of the commit the .c is a copy of (939e18d7) is pinned beside it and found first. */
    CHECK(dm_file_sha256_is(R0572_TESTS_DIR "/ref/am_disk_menu.h", "4ed65aa62cc3c6f33ad15427f4bec6d29c230f83e5fe300c5fd6ac2bc49925a9"), "the pinned header beside it (939e18d7's am_disk_menu.h, AM_DM_COLS 80)");
    for (li = 0; li < sizeof lens / sizeof lens[0]; li++) {
        unsigned L = lens[li], i;
        char *f = (char *)malloc(300);
        for (i = 0; i < 300u; i++) mkname(g_names[i], i, L);
        mkname(f, 31u, L); g_n.foreign = f;
        for (di = 0; di < 3u; di++) for (st = 0; st < 9u; st++) for (oi = 0; oi < sizeof outs / sizeof outs[0]; oi++)
        for (busy = 0; busy < 2u; busy++) for (aw = 0; aw < 2u; aw++) for (cur = 0; cur < 3u; cur++) {
            am_dm_hostview_t hv; am_dm_view_t v; ref_hv_t rh; ref_view_t rv; unsigned gs[2];
            memset(&hv, 0, sizeof hv); memset(&rh, 0, sizeof rh);
            v = mkview(cur == 0 ? 0u : (cur == 1 ? 7u : 256u), 0);
            v.drive = (uint8_t)di; v.busy = (uint8_t)busy; v.current = (uint16_t)(cur == 2 ? 255 : (cur == 1 ? 6 : 0)); v.place = (uint16_t)(cur == 2 ? 100 : 3);
            rv.count = v.count; rv.place = v.place; rv.current = v.current; rv.drive = v.drive; rv.busy = v.busy;
            hv.state = rh.state = AM_DM_OPEN; hv.status = rh.status = (uint8_t)st; hv.awaiting = rh.awaiting = (uint8_t)aw;
            hv.cursor = rh.cursor = (uint16_t)(cur == 2 ? 253 : (cur == 1 ? 5 : 0)); hv.req_index_plus1 = rh.req_index_plus1 = (uint16_t)(cur ? 2 : 0);
            hv.tab = 0; hv.req_unit = 0;
            for (r = 1; r <= 14u; r++) {
                char gc[80], rc[80]; unsigned ga, ra; unsigned c; int same = 1;
                ga = comp(&hv, &v, outs[oi], 0, r, gc, gs);
                ra = r0569_am_dm_row_text(&rh, &rv, outs[oi], &g_n, r, rc);
                n++;
                if (ga != ra || gs[0] != 0u || gs[1] != 0u) same = 0;
                /* R0575 (ADR-0086 A5.4, spec 12.3): was `for (c = 0; c < 80u; c++) if (gc[c] != rc[c]) same = 0;`; the composer is 78 cells, so the relation of fr_rel.h applies */
                (void)c; if (!fr_rel(gc, rc, r, ' ')) same = 0;
                if (!same) { if (bad++ < 3u) { printf("  L %u drive %u st %u out %d busy %u cur %u row %u\n", L, di, st, (int)outs[oi], busy, cur, r); show("xd vs r0569", r, gc, rc); } }
            }
        }
        free(f);
    }
    CHECK(bad == 0u, "rows 1-14 equal R0569's in %u cases (%u differ)", n, bad);
    g_n.foreign = "Foreign_power_on.adf";
    for (r = 0; r < 300u; r++) snprintf(g_names[r], sizeof g_names[r], "Disk_%03u.adf", r);

    SECTION("T-XD-IDENT: a name byte below 0x20 reaches the cell as 0x7F (spec 8.2); printable bytes are equal cell for cell");
    {
        unsigned b, bad2 = 0;
        for (b = 0; b < 256u; b++) {
            am_dm_hostview_t hv; am_dm_view_t v; char gc[80]; unsigned gs[2];
            v = mkview(3, 0); v.drive = AM_DM_DRIVE_CATALOGUED; v.current = 1;
            memset(&hv, 0, sizeof hv); hv.state = AM_DM_OPEN; hv.cursor = 1;
            snprintf(g_names[1], sizeof g_names[1], "A_B_C");
            g_names[1][2] = (char)b; if (b == 0u) g_names[1][2] = 'x';
            (void)comp(&hv, &v, AM_DM_OUT_NONE, 0, 4, gc, gs);
            if (b >= 1u && b < 0x20u) { if ((unsigned char)gc[2 + 2] != 0x7Fu) bad2++; }
            else if (b >= 0x20u && b != 0x7Fu) { if ((unsigned char)gc[2 + 2] != (unsigned char)b) bad2++; }
        }
        CHECK(bad2 == 0u, "name bytes 0x01-0x1F map to 0x7F; 0x20-0x7E and 0x80-0xFF pass through (%u wrong)", bad2);
        snprintf(g_names[1], sizeof g_names[1], "Disk_001.adf");
    }
}

int main(void)
{
    unsigned i;
    for (i = 0; i < 300u; i++) snprintf(g_names[i], sizeof g_names[i], "Disk_%03u.adf", i);
    t_keys();
    t_rows();
    t_ident();
    return dm_done("R0572 T-XD-KEYS, T-XD-ROWS, T-XD-IDENT");
}
