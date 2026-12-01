/*
 * sel_loop.h - R0576 Gate 3 (tests): THE SELECTION LOOP of SPEC OP-5.4, written in the TEST from the specification's text (not copied from the glue), so that the unit tests (T-SEL,
 * T-PROJ, T-CPRO-EQ, T-RECV) and the model cross-check (check_pad_model.py through pad_xcheck.c) read am_hid_select + am_hid_select_project + the UNEDITED walk as the glue does.
 * The glue's own loop (usbh_ptr_pad_walk, usb_ptr.c) is tested by T-PADGLUE on the fake xHCI. The scratch is the union of SPEC OP-6.5 (the report-length table is the projection
 * buffer's first 512 bytes), so that a call made on a buffer a previous projection filled is a real case (C3-2).
 */
#ifndef R0576_SEL_LOOP_H
#define R0576_SEL_LOOP_H

#include <stdint.h>
#include <string.h>
#include "am_hid_select.h"
#include "am_hid_descriptor.h"

typedef union { uint8_t proj[AM_HID_SEL_DESC_MAX]; uint16_t replen[256]; } sel_scratch_t;   /* SPEC OP-6.5 */

typedef struct {
    int verdict;                        /* AM_HID_SEL_* */
    uint32_t app;                       /* page << 16 | usage, or AM_HID_SEL_NOAPP */
    int ncoll, rid, ncand, plen, f, prj;
    am_pad_map_t map;                   /* the winning map (DRIVEN) */
    uint8_t proj[AM_HID_SEL_DESC_MAX];  /* the winning projection */
    am_hid_sel_t info;
} sel_res_t;

static int sel_fmask(const am_pad_map_t *m)     /* SPEC OP-11.1 f: 1 hat, 2 X, 4 Y, 8 button 0, 16 button 1 */
{
    return (m->hat.found ? 1 : 0) | (m->axis_x.found ? 2 : 0) | (m->axis_y.found ? 4 : 0) | (m->button[0].found ? 8 : 0) | (m->button[1].found ? 16 : 0);
}

/* one interface: the verdict and the PADCLS fields of SPEC OP-11.1's table (POOLFULL is the glue's: never here) */
static void sel_run_on(sel_scratch_t *sc, const uint8_t *d, uint32_t len, uint16_t mps, sel_res_t *r)
{
    am_hid_sel_verdict_t v;
    int k, fr = -1, frid = 0;

    memset(r, 0, sizeof *r);
    v = am_hid_select(d, (uint16_t)(len > 0xFFFFu ? 0xFFFFu : len), mps, &r->info, sc->replen);
    r->app = r->info.app;
    r->ncoll = r->info.ncoll;
    r->ncand = r->info.ncand;
    r->verdict = (int)v;
    if (v != AM_HID_SEL_DRIVEN) {
        r->rid = v == AM_HID_SEL_MULTIPKT ? r->info.bad_rid : 0;
        return;
    }
    for (k = 0; k < r->info.ncand; k++) {
        uint16_t plen = 0u;
        uint8_t rw = 0u;
        am_pad_map_t m;
        if (r->info.cand[k].refusal != AM_HID_SEL_DRIVEN) {
            if (fr < 0) { fr = r->info.cand[k].refusal; frid = r->info.cand[k].rid; }
            continue;
        }
        if (am_hid_select_project(d, (uint16_t)len, &r->info, r->info.cand[k].rid, sc->proj, (uint16_t)sizeof sc->proj, &plen, &rw) != AM_HID_SEL_DRIVEN) {
            if (fr < 0) { fr = AM_HID_SEL_LONG; frid = r->info.cand[k].rid; }
            continue;
        }
        r->prj |= rw;
        if (am_hid_descriptor_walk(sc->proj, plen, &m)) {
            r->verdict = AM_HID_SEL_DRIVEN;
            r->rid = r->info.cand[k].rid;
            r->plen = plen;
            r->f = sel_fmask(&m);
            r->map = m;
            memcpy(r->proj, sc->proj, plen);
            return;
        }
    }
    if (fr >= 0) {
        r->verdict = fr;
        r->rid = frid;
    } else {
        r->verdict = AM_HID_SEL_STRUCT;
        r->rid = 0;
    }
}

static void sel_run(const uint8_t *d, uint32_t len, uint16_t mps, sel_res_t *r)
{
    static sel_scratch_t sc;
    sel_run_on(&sc, d, len, mps, r);
}

static const char *sel_vname(int v)             /* SPEC OP-11.1's verdict names */
{
    static const char *n[] = { "driven", "notjoy", "struct", "long", "malformed", "pushdeep", "extusage", "fieldbig", "multipkt", "poolfull", "toorid" };
    return v >= 0 && v <= 10 ? n[v] : "?";
}

/* the predicted PADCLS line without t=, slot=, if= and dt= (rdesc_check.py's pad_line form after "if=<i> ") */
static void sel_line(const sel_res_t *r, uint32_t srclen, uint16_t mps, char *out, size_t cap)
{
    char app[24];
    if (r->app == AM_HID_SEL_NOAPP) snprintf(app, sizeof app, "none");
    else snprintf(app, sizeof app, "%x:%x", (unsigned)(r->app >> 16), (unsigned)(r->app & 0xFFFFu));
    snprintf(out, cap, "coll=0/%d verdict=%s app=%s rid=%d cand=%d extra=%d len=%u/%d mps=%u f=0x%02x", r->ncoll, sel_vname(r->verdict), app, r->rid, r->ncand,
             r->ncoll > 1 ? r->ncoll - 1 : 0, (unsigned)srclen, r->plen, (unsigned)mps, (unsigned)r->f);
}

#endif
