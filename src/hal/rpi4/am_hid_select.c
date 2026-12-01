/*
 * am_hid_select.c - R0576 (ADR-0090 Amendment A5, RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; releases/R0576_USB_Other_Pads/specs/usb_other_pads.md revision 5,
 * section 5, OP-4, OP-5.1-5.5): the selection (pass 1) and the projection (pass 2) of a HID report descriptor, the Pi-only wrapper over the UNEDITED shared walk (his D6 a).
 * Freestanding and pure (A5.2, K4): no static object, no table, no string, no function pointer, no call outside this file; every loop is bounded by the descriptor's length
 * (at most AM_HID_SEL_DESC_MAX bytes, refused LONG beyond) or by a constant. Every clause names the statement of the specification it implements.
 */
#include "am_hid_select.h"

/* item_data_len's rule (am_hid_descriptor.c:16-19): the size code 3 means FOUR data bytes */
static uint32_t sel_dlen(uint32_t prefix)
{
    return (prefix & 3u) == 3u ? 4u : (prefix & 3u);
}

/* the item's data, little-endian, unsigned (as the walk's item_data, am_hid_descriptor.c:21-30) */
static uint32_t sel_data(const uint8_t *p, uint32_t n)
{
    uint32_t v = 0u, i;

    for (i = 0u; i < n; i++) {
        v |= (uint32_t)p[i] << (8u * i);
    }
    return v;
}

/* signed by the item's width, as the walk reads Logical Minimum and Maximum (item_data_signed, am_hid_descriptor.c:34-45) */
static int32_t sel_sdata(const uint8_t *p, uint32_t n)
{
    uint32_t v = sel_data(p, n);

    if (n == 1u && (v & 0x80u) != 0u) {
        return (int32_t)(v | 0xFFFFFF00u);
    }
    if (n == 2u && (v & 0x8000u) != 0u) {
        return (int32_t)(v | 0xFFFF0000u);
    }
    return (int32_t)v;
}

typedef struct {                        /* THE SHADOW GLOBALS (OP-5.2): untruncated, as the walk reads them where it reads them */
    uint32_t page;                      /* the Usage Page, cast to 16 bits as the walk casts it (am_hid_descriptor.c:214) */
    int32_t  lmin, lmax;                /* read signed by the item's width, as the walk */
    uint32_t lmax_w;                    /* the data width (0, 1, 2 or 4) of the Logical Maximum item in force (C2-3) */
    uint32_t size, count;               /* Report Size and Report Count, UNTRUNCATED (W6) */
    uint32_t rid;                       /* the Report ID in force (1..255; 0 none) */
} sel_shadow_t;

static void sel_shadow_copy(sel_shadow_t *d, const sel_shadow_t *s)
{
    d->page = s->page;
    d->lmin = s->lmin;
    d->lmax = s->lmax;
    d->lmax_w = s->lmax_w;
    d->size = s->size;
    d->count = s->count;
    d->rid = s->rid;
}

static void sel_shadow_zero(sel_shadow_t *g)
{
    g->page = 0u;
    g->lmin = 0;
    g->lmax = 0;
    g->lmax_w = 4u;
    g->size = 0u;
    g->count = 0u;
    g->rid = 0u;
}

/* the report's bytes for `bits` Input bits of Report ID r: (r != 0) + ceil(bits / 8) (OP-5.2) */
static uint32_t sel_replen(uint32_t r, uint32_t bits)
{
    return (r != 0u ? 1u : 0u) + (bits + 7u) / 8u;
}

/* a refusal of the descriptor as a whole: pass 1 stops; the record prints coll=0/0, app=none, cand=0 (OP-4.6, OP-11.1's last row) */
static am_hid_sel_verdict_t sel_desc_refuse(am_hid_sel_t *info, am_hid_sel_verdict_t v)
{
    info->ncoll = 0u;
    info->app = AM_HID_SEL_NOAPP;
    info->ncand = 0u;
    info->bad_rid = 0u;
    return v;
}

am_hid_sel_verdict_t am_hid_select(const uint8_t *desc, uint16_t len, uint16_t mps, am_hid_sel_t *info, uint16_t *replen)
{
    sel_shadow_t g, stack[AM_HID_SEL_PUSH_MAX];
    uint32_t sp = 0u, depth = 0u, pos, i, k;
    uint32_t delim = 0u, delim_seen = 0u;                   /* a Delimiter set open; a Delimiter item since the last Main item */
    uint32_t fu_set = 0u, fu_page = 0u, fu_usage = 0u, fu_ext = 0u;   /* the FIRST Usage item since the last Main item: its page if 4-byte, its usage, whether 4-byte */
    uint32_t first_top = AM_HID_SEL_NOAPP, jcount = 0u, in_sel = 0u;
    uint32_t any_rid = 0u, rid0_input = 0u, outside_noid = 0u;
    uint32_t outside_ids[8];                                /* the 256-bit set of Report IDs of Input items of OTHER top-level collections (OP-5.2) */
    uint32_t cref = AM_HID_SEL_DRIVEN;                      /* the first refusal raised inside the selected collection, in scan order */
    uint32_t ext_set = 0u, ext_first = 0u, ext_diff = 0u;   /* the pending 4-byte Usages' pages since the last Main item (C2-1) */
    uint32_t nc = 0u;
    uint8_t  crid[AM_HID_SEL_RID_MAX], cref1[AM_HID_SEL_RID_MAX];

    for (i = 0u; i < 256u; i++) {                           /* C3-2: the table is ZEROED at the entry of every call (the storage held the previous interface's projection) */
        replen[i] = 0u;
    }
    for (i = 0u; i < 8u; i++) {
        outside_ids[i] = 0u;
    }
    for (i = 0u; i < AM_HID_SEL_RID_MAX; i++) {
        crid[i] = 0u;
        cref1[i] = (uint8_t)AM_HID_SEL_DRIVEN;
        info->cand[i].rid = 0u;
        info->cand[i].refusal = (uint8_t)AM_HID_SEL_DRIVEN;
        info->cand[i].length = 0u;
    }
    info->app = AM_HID_SEL_NOAPP;
    info->ncoll = 0u;
    info->ncand = 0u;
    info->bad_rid = 0u;
    info->sel_start = 0u;
    info->sel_end = 0u;
    info->rsv[0] = 0u;
    info->rsv[1] = 0u;
    sel_shadow_zero(&g);
    if (len > AM_HID_SEL_DESC_MAX) {
        return sel_desc_refuse(info, AM_HID_SEL_LONG);      /* OP-10.3: the descriptor over 1,024 bytes */
    }
    /* any Report ID item anywhere (C2-4 decides at the END of the pass); a long or truncated item anywhere is MALFORMED before anything else is read (W5) */
    for (pos = 0u; pos < len; pos += 1u + sel_dlen(desc[pos])) {
        if (desc[pos] == 0xFEu || pos + 1u + sel_dlen(desc[pos]) > len) {
            return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);
        }
        if (((desc[pos] >> 2) & 3u) == AM_RI_TYPE_GLOBAL && (desc[pos] >> 4) == AM_RI_GLOBAL_REPORT_ID) {
            any_rid = 1u;
        }
    }
    for (pos = 0u; pos < len; pos += 1u + sel_dlen(desc[pos])) {
        uint32_t p = desc[pos], tag = p >> 4, type = (p >> 2) & 3u, n = sel_dlen(p), v;
        const uint8_t *d = desc + pos + 1u;

        v = sel_data(d, n);
        if (type == AM_RI_TYPE_GLOBAL) {
            switch (tag) {
            case AM_RI_GLOBAL_USAGE_PAGE: g.page = v & 0xFFFFu; break;
            case AM_RI_GLOBAL_LOGICAL_MIN: g.lmin = sel_sdata(d, n); break;
            case AM_RI_GLOBAL_LOGICAL_MAX: g.lmax = sel_sdata(d, n); g.lmax_w = n; break;
            case AM_RI_GLOBAL_REPORT_SIZE: g.size = v; break;
            case AM_RI_GLOBAL_REPORT_COUNT: g.count = v; break;
            case AM_RI_GLOBAL_REPORT_ID:
                if (v == 0u || v > 255u) {
                    return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);      /* HID p.46, l.1821: Report ID zero is reserved; above 255 does not fit the report's first byte */
                }
                g.rid = v;
                break;
            case 10u:                                                         /* Push (HID 6.2.2.7) */
                if (sp >= AM_HID_SEL_PUSH_MAX) {
                    return sel_desc_refuse(info, AM_HID_SEL_PUSHDEEP);
                }
                sel_shadow_copy(&stack[sp++], &g);
                break;
            case 11u:                                                         /* Pop */
                if (sp == 0u) {
                    return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);
                }
                sel_shadow_copy(&g, &stack[--sp]);
                break;
            default:
                break;
            }
        } else if (type == AM_RI_TYPE_LOCAL) {
            if (tag == 10u) {                                                 /* Delimiter (HID 6.2.2.8): 1 opens a set, 0 closes it; anything else is not a Delimiter HID defines */
                delim_seen = 1u;
                if (n != 0u && v == 1u) {
                    if (delim) {
                        return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);  /* open inside open */
                    }
                    delim = 1u;
                } else if (n != 0u && v == 0u) {
                    if (!delim) {
                        return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);  /* close without open */
                    }
                    delim = 0u;
                } else {
                    return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);
                }
            } else if (tag == AM_RI_LOCAL_USAGE || tag == AM_RI_LOCAL_USAGE_MIN || tag == AM_RI_LOCAL_USAGE_MAX) {
                if (tag == AM_RI_LOCAL_USAGE && !fu_set) {
                    fu_set = 1u;                                              /* OP-4.1: the collection's usage is the first Local Usage since the previous Main item */
                    fu_ext = n == 4u ? 1u : 0u;
                    fu_page = v >> 16;
                    fu_usage = v & 0xFFFFu;
                }
                if (in_sel && n == 4u) {
                    if (tag != AM_RI_LOCAL_USAGE) {
                        if (cref == AM_HID_SEL_DRIVEN) {
                            cref = AM_HID_SEL_EXTUSAGE;                       /* a 4-byte Usage Minimum or Maximum keeps 32 bits in the walk (:247-253): at the item */
                        }
                    } else if (!ext_set) {
                        ext_set = 1u;
                        ext_first = v >> 16;                                  /* C2-1: judged at the Input item that consumes it */
                    } else if ((v >> 16) != ext_first) {
                        ext_diff = 1u;
                    }
                }
            }
        } else if (type == AM_RI_TYPE_MAIN) {
            if (delim) {
                return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);          /* a Main item inside an open Delimiter set */
            }
            if (tag == AM_RI_MAIN_COLLECTION) {
                if (depth == 0u && v == 1u) {                                 /* a TOP-LEVEL APPLICATION collection (OP-4.1) */
                    uint32_t app;
                    if (delim_seen) {
                        return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);  /* HID l.2135: no Delimiter on an Application collection's usage (C2-8 b) */
                    }
                    if (!fu_set) {
                        app = g.page << 16 | 0xFFFFu;                         /* N3-3: no Usage item: usage 0xFFFF */
                    } else {
                        app = (fu_ext ? fu_page : g.page) << 16 | fu_usage;   /* C-9: the page in force AT THE COLLECTION ITEM (or the 4-byte usage's own) */
                    }
                    if (first_top == AM_HID_SEL_NOAPP) {
                        first_top = app;
                    }
                    if ((app >> 16) == AM_HID_SEL_PAGE_DESKTOP && ((app & 0xFFFFu) == AM_HID_SEL_USAGE_JOY || (app & 0xFFFFu) == AM_HID_SEL_USAGE_PAD)) {
                        if (jcount == 0u) {                                   /* the FIRST joystick or gamepad collection is the selected one (his Domanda 7 b, OP-4.5) */
                            in_sel = 1u;
                            info->sel_start = (uint16_t)pos;
                            info->app = app;
                        }
                        jcount++;
                    }
                }
                depth++;
            } else if (tag == AM_RI_MAIN_COLLECTION_END) {
                if (depth == 0u) {
                    return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);      /* an End Collection at depth 0 */
                }
                depth--;
                if (depth == 0u && in_sel) {
                    in_sel = 0u;
                    info->sel_end = (uint16_t)pos;
                }
            } else if (tag == AM_RI_MAIN_INPUT) {
                uint32_t r = g.rid;
                uint64_t sum = (uint64_t)replen[r] + (uint64_t)g.size * (uint64_t)g.count;   /* untruncated, in uint64 (C2-2) */

                replen[r] = (uint16_t)(sum > AM_HID_SEL_REP_CLAMP ? AM_HID_SEL_REP_CLAMP : sum);
                if (r == 0u) {
                    rid0_input = 1u;                                          /* C2-4: descriptor-wide */
                }
                if (in_sel) {
                    if (g.size == 0u && g.count > 0u && cref == AM_HID_SEL_DRIVEN) {
                        cref = AM_HID_SEL_MALFORMED;                          /* a field of no bits */
                    }
                    if (ext_set && (ext_diff || ext_first != g.page) && cref == AM_HID_SEL_DRIVEN) {
                        cref = AM_HID_SEL_EXTUSAGE;                           /* C2-1: the page in force AT THIS INPUT */
                    }
                    for (k = 0u; k < nc && crid[k] != r; k++) {
                    }
                    if (k == nc) {
                        if (nc == AM_HID_SEL_RID_MAX) {
                            if (cref == AM_HID_SEL_DRIVEN) {
                                cref = AM_HID_SEL_TOORID;
                            }
                        } else {
                            crid[nc++] = (uint8_t)r;
                        }
                    }
                    if (k < nc && cref1[k] == AM_HID_SEL_DRIVEN && (g.size > 255u || g.count > 255u)) {
                        cref1[k] = (uint8_t)AM_HID_SEL_FIELDBIG;              /* W6: the walk keeps one byte of each */
                    }
                } else if (r == 0u) {
                    outside_noid = 1u;
                } else {
                    outside_ids[r >> 5] |= 1u << (r & 31u);
                }
            }
            fu_set = 0u;                                                      /* every Main item clears the locals, as the walk (:259-271) */
            delim_seen = 0u;
            ext_set = 0u;
            ext_diff = 0u;
        }
        /* a reserved item type (3) is skipped, as the walk skips it (am_hid_descriptor.c:276-277): it clears nothing */
    }
    /* ---- the end of the pass: the refusals of the descriptor as a whole, in this order (OP-4.6 (1)) */
    if (depth != 0u || delim) {
        return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);
    }
    if (rid0_input && any_rid) {
        return sel_desc_refuse(info, AM_HID_SEL_MALFORMED);                  /* C2-4: HID p.49, l.1992-1993 */
    }
    info->ncoll = (uint16_t)jcount;
    info->ncand = (uint8_t)nc;
    info->bad_rid = 0u;
    for (k = 0u; k < nc; k++) {
        info->cand[k].rid = crid[k];
        info->cand[k].refusal = cref1[k];
        info->cand[k].length = (uint16_t)sel_replen(crid[k], replen[crid[k]]);
    }
    if (jcount > 0u) {
        for (i = 0u; i < 256u; i++) {
            if (replen[i] != 0u && sel_replen(i, replen[i]) > (uint32_t)mps) {
                info->bad_rid = (uint8_t)i;                                   /* C2-2: a report longer than one packet, whatever its collection; the LOWEST such ID */
                return AM_HID_SEL_MULTIPKT;
            }
        }
    }
    if (jcount == 0u) {
        info->app = first_top;
        info->ncand = 0u;
        return AM_HID_SEL_NOTJOY;
    }
    /* ---- the selected collection (OP-4.6 (2)-(4)) */
    if (cref != AM_HID_SEL_DRIVEN) {
        info->ncand = 0u;                                                     /* found before the candidates are judged: cand=0 (OP-11.1's table) */
        return (am_hid_sel_verdict_t)cref;
    }
    if (nc == 0u) {
        nc = 1u;                                                              /* no Input item: the single candidate "no Report ID" */
        info->ncand = 1u;
        info->cand[0].rid = 0u;
        info->cand[0].refusal = (uint8_t)AM_HID_SEL_DRIVEN;
        info->cand[0].length = (uint16_t)sel_replen(0u, replen[0]);
    }
    for (k = 0u; k < nc; k++) {
        uint32_t r = info->cand[k].rid;
        if ((r == 0u && outside_noid) || (r != 0u && (outside_ids[r >> 5] & (1u << (r & 31u))) != 0u)) {
            info->ncand = 0u;
            return AM_HID_SEL_MALFORMED;                                      /* HID p.67, l.2884: a report shared with another top-level collection */
        }
    }
    for (k = 0u; k < nc; k++) {
        uint32_t b = (uint32_t)mps < AM_HID_SEL_COPY_MAX ? (uint32_t)mps : AM_HID_SEL_COPY_MAX;
        if (info->cand[k].refusal == AM_HID_SEL_DRIVEN && info->cand[k].length > b) {
            info->cand[k].refusal = (uint8_t)AM_HID_SEL_MULTIPKT;           /* the 64-byte copy bound, min(MPS, 64) (OP-7.3 (b)) */
        }
    }
    return AM_HID_SEL_DRIVEN;
}

/* ---- pass 2: the projection (OP-5.3) ---------------------------------------------------------------------------------------------------- */
typedef struct {
    uint8_t *o;
    uint32_t n, cap, over;
} sel_out_t;

static void sel_put(sel_out_t *w, uint32_t b)
{
    if (w->n < w->cap) {
        w->o[w->n] = (uint8_t)b;
    } else {
        w->over = 1u;                                                         /* more than proj_cap: LONG (C2-8 a); nothing is written past the buffer */
    }
    w->n++;
}

/* one Global item in 4-byte data (size code 3): C-4, so that the walk reads exactly the int32 (and casts Usage Page, Report Size and Count as it cast the original) */
static void sel_put4(sel_out_t *w, uint32_t prefix, uint32_t v)
{
    sel_put(w, prefix | 3u);
    sel_put(w, v & 0xFFu);
    sel_put(w, (v >> 8) & 0xFFu);
    sel_put(w, (v >> 16) & 0xFFu);
    sel_put(w, v >> 24);
}

/* the SNAPSHOT of the shadow: Usage Page, Logical Minimum, Logical Maximum, Report Size, Report Count (OP-5.3 (1)) */
static void sel_snapshot(sel_out_t *w, const sel_shadow_t *g)
{
    sel_put4(w, 0x04u, g->page);
    sel_put4(w, 0x14u, (uint32_t)g->lmin);
    sel_put4(w, 0x24u, (uint32_t)g->lmax);
    sel_put4(w, 0x74u, g->size);
    sel_put4(w, 0x94u, g->count);
}

static void sel_put_raw(sel_out_t *w, uint32_t prefix, const uint8_t *d, uint32_t n)
{
    uint32_t i;

    sel_put(w, prefix);
    for (i = 0u; i < n; i++) {
        sel_put(w, d[i]);
    }
}

am_hid_sel_verdict_t am_hid_select_project(const uint8_t *desc, uint16_t len, const am_hid_sel_t *info, uint8_t rid, uint8_t *proj, uint16_t proj_cap, uint16_t *plen,
                                           uint8_t *rewrote)
{
    sel_shadow_t g, stack[AM_HID_SEL_PUSH_MAX];
    sel_out_t w;
    uint32_t sp = 0u, pos, in_set = 0u, kept = 0u, a = info->sel_start, b = info->sel_end;
    int32_t wl = 0;                                                           /* the Logical Maximum the WALK holds at this point of the output (C2-3) */

    w.o = proj;
    w.n = 0u;
    w.cap = proj_cap;
    w.over = 0u;
    *rewrote = 0u;
    *plen = 0u;
    sel_shadow_zero(&g);
    for (pos = 0u; pos < len && pos + 1u + sel_dlen(desc[pos]) <= len && pos <= b; pos += 1u + sel_dlen(desc[pos])) {
        uint32_t p = desc[pos], tag = p >> 4, type = (p >> 2) & 3u, n = sel_dlen(p), inside = pos >= a;
        const uint8_t *d = desc + pos + 1u;

        if (pos == a) {
            sel_snapshot(&w, &g);                                             /* (1) the globals in force at the selected collection's start */
            wl = g.lmax;
            if (rid != 0u) {
                sel_put(&w, 0x85u);                                           /* (2) `Report ID c` once */
                sel_put(&w, rid);
            }
        }
        if (type == AM_RI_TYPE_GLOBAL) {
            uint32_t v = sel_data(d, n);
            switch (tag) {
            case AM_RI_GLOBAL_USAGE_PAGE: g.page = v & 0xFFFFu; break;
            case AM_RI_GLOBAL_LOGICAL_MIN: g.lmin = sel_sdata(d, n); break;
            case AM_RI_GLOBAL_LOGICAL_MAX: g.lmax = sel_sdata(d, n); g.lmax_w = n; break;
            case AM_RI_GLOBAL_REPORT_SIZE: g.size = v; break;
            case AM_RI_GLOBAL_REPORT_COUNT: g.count = v; break;
            case AM_RI_GLOBAL_REPORT_ID: g.rid = v; break;
            case 10u:                                                         /* Push: dropped (pass 1 bounded the depth) */
                if (sp < AM_HID_SEL_PUSH_MAX) {
                    sel_shadow_copy(&stack[sp++], &g);
                }
                continue;
            case 11u:                                                         /* Pop: replaced by the snapshot of the restored shadow */
                if (sp > 0u) {
                    sel_shadow_copy(&g, &stack[--sp]);
                }
                if (inside) {
                    sel_snapshot(&w, &g);
                    wl = g.lmax;
                    *rewrote = 1u;
                }
                continue;
            default:
                break;
            }
            if (tag == AM_RI_GLOBAL_REPORT_ID) {
                if (inside) {
                    *rewrote = 1u;                                            /* Report ID items are DROPPED (W4) */
                }
                continue;
            }
            if (inside) {
                sel_put_raw(&w, p, d, n);
                if (tag == AM_RI_GLOBAL_LOGICAL_MAX) {
                    wl = g.lmax;
                }
            }
            continue;
        }
        if (!inside) {
            continue;
        }
        if (type == AM_RI_TYPE_LOCAL && tag == 10u) {
            in_set = sel_data(d, n) == 1u ? 1u : 0u;                          /* W7: the Delimiter items are dropped */
            kept = 0u;
            *rewrote = 1u;
            continue;
        }
        if (type == AM_RI_TYPE_LOCAL && in_set && (tag == AM_RI_LOCAL_USAGE || tag == AM_RI_LOCAL_USAGE_MIN || tag == AM_RI_LOCAL_USAGE_MAX)) {
            if (tag == AM_RI_LOCAL_USAGE && kept == 0u) {
                kept = 1u;                                                    /* the FIRST usage of the set: a Usage item ... */
            } else if (tag == AM_RI_LOCAL_USAGE_MIN && kept == 0u) {
                kept = 2u;                                                    /* ... or a Usage Minimum with its Usage Maximum */
            } else if (tag == AM_RI_LOCAL_USAGE_MAX && kept == 2u) {
                kept = 1u;
            } else {
                *rewrote = 1u;                                                /* an alternative: dropped */
                continue;
            }
            sel_put_raw(&w, p, d, n);
            continue;
        }
        if (type == AM_RI_TYPE_MAIN && tag == AM_RI_MAIN_INPUT) {
            if (g.rid != rid) {
                p = 0xB0u | (p & 3u);                                         /* a foreign Input becomes a Feature item of the same length: no cursor move (W2) */
                *rewrote = 1u;
            } else {
                int32_t want = g.lmax;
                if (g.lmin >= 0 && g.lmax < 0 && (g.lmax_w == 1u || g.lmax_w == 2u)) {
                    uint32_t uv = (uint32_t)g.lmax & (g.lmax_w == 1u ? 0xFFu : 0xFFFFu);       /* W8: the item's width, unsigned (HID 5.8, 6.2.2.7) */
                    if (g.size >= 32u || uv <= (1u << g.size) - 1u) {
                        want = (int32_t)uv;                                   /* C3-1: only a maximum the field CAN reach is repaired */
                    }
                }
                if (want != wl) {
                    sel_put4(&w, 0x24u, (uint32_t)want);                     /* one explicit 4-byte Logical Maximum per CHANGE of the maximum */
                    wl = want;
                    *rewrote = 1u;
                }
            }
        }
        sel_put_raw(&w, p, d, n);
    }
    if (w.over) {
        return AM_HID_SEL_LONG;
    }
    *plen = (uint16_t)w.n;
    return AM_HID_SEL_DRIVEN;
}
