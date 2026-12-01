/*
 * usb_ptr.c - R0574 (ADR-0090 Amendment A4, ADR-0093 Amendment A1, both RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"; N-3 RATIFIED 2026-11-29;
 * releases/R0574_USB_Mouse_Joystick/specs/usb_mouse_joystick.md revision 3, sections 5-8 and 21): THE VIRTUAL MCU'S POINTING AND SWITCH HALVES on core 3 - the glue that runs the
 * mouse converter (am_mouse_report) and the pad decoder (am_pad_report) on a boot mouse's and the Competition Pro's reports and hands their 5-byte frames to core 0 on
 * R0573's virtual wire, through R0573's packetizer (one SEQ stream) and R0573's stage and publisher (usb_kbd.c).
 * Built only with AMINDS_USB_PTR (macro AM_CORES_USB_PTR), in the K RANGE of ADR-0090 A3 as extended by A4.2:
 * no static storage (K4: every datum is in usbh_state.ptr), ONE callback address formed, in usbh_ptr_init (K3), no clock and no hardware accessor (the tick receives `now`),
 * no call but the glue's, the units' and the closed list of K1 (usbh_log, usbh_job_push, usbh_job_queued, usbh_pipe_arm, usbh_buf8, usbh_dead) plus the three extern helpers of usb_kbd.o.
 * Every extern function of the file is named usbh_ptr_* (MJ-2).
 * R0576 (ADR-0090 Amendment A5, ADR-0093 Amendment A2, RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; releases/R0576_USB_Other_Pads/specs/usb_other_pads.md revision 5, sections
 * 6-9): under AM_CORES_USB_PAD (the option AMINDS_USB_PAD) the switch half drives EVERY standard joystick: the ninth entry point usbh_ptr_pad_walk (the selection at E15, into a SCRATCH map,
 * then a slot of the pool), one slot per pad (the named device's from the template), the Report ID check, the OR of the mounted pads' words, the pad as STATE with a deferral (the dirty flag).
 * Every R0576 line is under #ifdef AM_CORES_USB_PAD; R0574's text is unchanged (under #else where an R0576 branch replaces it).
 */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "usb_host.h"
#include "usb_cells.h"
#include "aminds/am_packet.h"

#define S usbh_state
#define K S.kb
#define P S.ptr

/* the contract's reserved bit 2 of DEV_STATUS (firmware/rp2040/src/main.c:121, ADR-0034 A1.2): "device unsupported"; the Pi ignores it on receipt (R-PAD1) */
#define PTR_DEV_UNSUPPORTED 0x04u

/* MJ-8.2: the arm needs per kind, a mouse report stages at most THREE frames (BTN, DX, DY), a pad report ONE; MJ-8.5: the same numbers are the room tests of a report. [CONV, MJ-19.6] */
#define PTR_NEED_MOUSE 15u
#define PTR_NEED_PAD   5u
/* N-3 (RATIFIED 2026-11-29): the floor and the repeat need one frame (5) plus PTR_EDGE_RESERVE (10): the room kept for the edge groups of two tenants while core 0 does not drain
 * (before kbd_input_init: R0573 N-8). PTR_TIMED_NEED_TEST (host builds only) lets a test reproduce the defect of N-2 with the old threshold 5. */
#define PTR_EDGE_RESERVE 10u
#ifdef PTR_TIMED_NEED_TEST
#define PTR_TIMED_NEED PTR_TIMED_NEED_TEST
#else
#define PTR_TIMED_NEED (5u + PTR_EDGE_RESERVE)
#endif

#ifdef USBH_HOST_FAKE
/* the host tests' seam between the room test and the arm decision of ONE report (MJ-8.2, Gate 2 attempt 2, C-A); in no image (USBH_HOST_FAKE is a host-only macro). Defined weak here so that every
 * host target links; the T-PTR test defines it strongly (tests/host/INTERFACE_NOTES_B.txt, item 3). */
void (*usbp_seam)(int where) __attribute__((weak));
#endif

/* the callback of the mouse converter: builds the packetizer's argument and sends (the RP2040's ptr_emit, main.c:88-95). Its address is formed ONCE, in usbh_ptr_init (K3). */
static void usbh_ptr_cb_mout(void *ctx, uint8_t type, uint8_t arg)
{
    am_kbd_out_t o;

    (void)ctx;
    o.type = type;
    o.arg = arg;
    am_packetizer_send(&K.pk, o);
}

/* one frame into the shared stage (the packetizer spends the SEQ value; the caller has tested the room) */
static void usbh_ptr_send(uint8_t type, uint8_t arg)
{
    am_kbd_out_t o;

    o.type = type;
    o.arg = arg;
    am_packetizer_send(&K.pk, o);
}

/* MJ-8.4: the stage guard (R0573 KB-6.5 generalised, the keyboard's unit NOT reset) then the publication. Returns the publisher's counts; a stage overrun ends in a note and DEAD. */
static usbh_pub_t usbh_ptr_finish(uint32_t guard)
{
    uint32_t over = guard != 0u ? usbh_kbd_stage_guard() : 0u;
    usbh_pub_t r = usbh_kbd_publish();

    if (over != 0u) {
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_PTSTAGE, over, 0u, 0u, 0u, 0u);
        usbh_dead(USBH_WHY_PTR);
    }
    return r;
}

#ifdef AM_CORES_USB_PAD
/* The three helpers that reach the publication (and so the stage guard's usbh_dead: usbh_pad_publish, usbh_pad_mount, usbh_pad_report) are static inline ALWAYS_INLINE, the
 * repository's form where a rule names the functions that may hold a call (am_pmu_rpi4.c, smp_den_worker_main_fw.c): R0574's K1 sentence "usbh_dead only from the named mount, unmount,
 * report, tick and hold_poll entry points" (MJ-5.3) then holds of the linked code word for word, with no list change (ADR-0090 A5.3 names none for usbh_dead). */
/* OP-6.4: a free slot of the pool (1..8 = slot + 1), or 0 (the pool is full) */
static uint32_t usbh_pad_slot_alloc(void)
{
    uint32_t i;

    for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
        if (!P.ps[i].used) {
            P.ps[i].used = 1u;
            P.ps[i].sw = 0u;
            return i + 1u;
        }
    }
    return 0u;
}

/* OP-6.4: the pipe's slot freed (its word cleared), pm 0 */
static void usbh_pad_slot_free(usbh_pipe_t *p)
{
    if (p->pm != 0u && p->pm <= AM_HID_MOUNT_SLOTS) {
        P.ps[p->pm - 1u].used = 0u;
        P.ps[p->pm - 1u].sw = 0u;
    }
    p->pm = 0u;
}

/* a map copied by a bounded byte loop, never an assignment of the struct (MJ-4.6's rule; K4/K5: no memcpy call), the stores through a volatile byte pointer as usbh_ptr_init copies the cell:
 * the loop stays an indexed byte copy (no merged pairs, no pre-decremented base below the object, which K7's static reading of the adrp would place outside usbh_state) */
static void usbh_pad_map_copy(am_pad_map_t *dst, const am_pad_map_t *src)
{
    uint32_t i;

    for (i = 0u; i < (uint32_t)sizeof(am_pad_map_t); i++) {
        ((volatile uint8_t *)dst)[i] = ((const uint8_t *)src)[i];
    }
}

/* OP-7.4, OP-7.5: the combined word = the OR of the words of the pool's slots (a slot of a pipe not yet mounted holds 0); published if it differs from the last sent and 5 bytes are free,
 * else NOTHING is staged and the dirty flag is set (px_defer once per episode). `own` is the word of the pad whose report asks (px_or: the OR changed what it alone would say), or
 * PAD_NO_OWN for the recomputation at a non-last unmount (no pad's report: px_or is not counted). */
#define PAD_NO_OWN 0x100u                                /* above every six-bit switch word */
static inline __attribute__((always_inline)) void usbh_pad_publish(uint32_t own)
{
    uint32_t i, c = 0u;
    usbh_pub_t r;

    for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
        if (P.ps[i].used) {
            c |= P.ps[i].sw;
        }
    }
    P.pd_comb = (uint8_t)c;
    if (c == P.pd_sent) {
        return;
    }
    if (usbh_kbd_free() >= PTR_NEED_PAD) {
        usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)c);
        r = usbh_ptr_finish(1u);
        P.pt[PD_CHG] += r.published;
        P.pt[PD_DROP] += r.dropped;
        P.pd_sent = (uint8_t)c;
        if (own != PAD_NO_OWN && c != own && r.published != 0u) {
            P.px[PX_OR]++;
        }
    } else if (!P.pd_dirty) {
        P.pd_dirty = 1u;
        P.px[PX_DEFER]++;
    }
}

/* OP-7.2, OP-7.10: the mount of a pk == 2 pipe (MJ-7.6 generalised). A generic pad's slot was taken at E15 (pm != 0); the NAMED device takes one here from the template P.map. */
static inline __attribute__((always_inline)) void usbh_pad_mount(usbh_pipe_t *p, uint32_t ws, uint32_t pi)
{
    usbh_pub_t r;
    uint32_t sl;

    if (p->pm == 0u) {                                    /* the named device (MJ-7.2): never walked */
        if (P.pt[PD_MAP] == 2u) {                         /* MJ-7.11: refused; 0x06 ONLY while the pad tracker is empty (OP-7.10, N-3) */
            if (am_hid_mount_count(&P.pmnt) == 0u) {
                usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | PTR_DEV_UNSUPPORTED));
                r = usbh_ptr_finish(1u);
                P.pt[PD_UNSUP] += r.published;
                P.pt[PD_DROP] += r.dropped;
            } else {
                P.px[PX_MFULL]++;                         /* the skipped 0x06 (N-11) */
            }
            return;
        }
        sl = usbh_pad_slot_alloc();
        if (sl == 0u) {
            P.px[PX_MFULL]++;                             /* the named device's pool-full at E16: armed and dropped as a non-pad pipe */
            P.pt[PD_OTHER]++;
            p->pk = 0u;
            return;
        }
        usbh_pad_map_copy(&P.ps[sl - 1u].map, &P.map);
        p->pm = (uint8_t)sl;
    }
    if (am_hid_mount_add(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
        P.pd_comb = 0u;                                   /* the first pad: one switch device for the guest (A2.1 item 2) */
        P.pd_sent = 0u;
        P.pd_dirty = 0u;
        P.pad_sw_last = 0u;
        P.px[PX_MOUNT]++;
        usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));
        r = usbh_ptr_finish(1u);
        P.pt[PD_MOUNT] += r.published;
        P.pt[PD_DROP] += r.dropped;
    } else if (am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
        P.px[PX_MOUNT]++;                                 /* a later pad: NOTHING is sent (N-4: has() after the add) */
    } else {
        usbh_pad_slot_free(p);                            /* the tracker FULL (8): not mounted, pk 0, armed and dropped as any non-pad 3/0/0 pipe (N-4, N-11) */
        P.pt[PD_OTHER]++;
        p->pk = 0u;
        P.px[PX_MFULL]++;
    }
}

/* OP-7.6: a pad pipe's unmount, or a classified pipe that never mounted (pm != 0 whatever pk). Returns 1 and *kind 2 when the LAST pad left and DEV_STATUS(0x02) is staged (no
 * SW_STATE(0)); *kind 3 when another pad remains (the caller recomputes the combined word, except at DEAD: N-2); 0 otherwise. */
static uint32_t usbh_pad_unmount_one(usbh_pipe_t *p, uint32_t ws, uint32_t pi, uint32_t *kind)
{
    if (p->pk == 2u && am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
        usbh_pad_slot_free(p);
        P.px[PX_UNMOUNT]++;
        if (am_hid_mount_remove(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
            P.pd_comb = 0u;
            P.pd_sent = 0u;
            P.pd_dirty = 0u;
            P.pad_sw_last = 0u;
            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);       /* no SW_STATE(0): the detach alone releases (MJ-7.10) */
            *kind = 2u;
            return 1u;
        }
        *kind = 3u;
        return 0u;
    }
    usbh_pad_slot_free(p);
    return 0u;
}

/* OP-7.3 (c)-(g): a mounted pad's report (the copy is made, len != 0) */
static inline __attribute__((always_inline)) void usbh_pad_report(usbh_pipe_t *p, const uint8_t *rep, uint32_t n)
{
    uint8_t sw;
    uint32_t k;

    if (p->pm == 0u || p->pm > AM_HID_MOUNT_SLOTS) {
        return;
    }
    k = p->pm - 1u;
    if (P.ps[k].map.report_id != 0u && rep[0] != P.ps[k].map.report_id) {
        P.px[PX_RID]++;                                   /* (d) a report of another ID of the same interface: nothing else (W2) */
        return;
    }
    P.pt[PD_REP]++;
    sw = am_pad_report_to_sw(&P.ps[k].map, rep, (uint16_t)n);       /* (e) the UNEDITED decoder (it skips the ID byte itself) */
    P.ps[k].sw = sw;
    usbh_pad_publish(sw);                                 /* (f), (g) */
}

/* OP-6.2: THE NINTH ENTRY POINT. At E15's completion of a class 3/0/0 interface of a non-named device: (1) LONG over 1,024 bytes; (2) the descriptor copied from the control buffer;
 * (3) the selection (layer 1, pass 1); (4) for each candidate the projection and the UNEDITED walk into a SCRATCH map on this frame (the live slot is never the walk's target: OP-6.3);
 * (5) on a pass a slot of the pool, the scratch map copied into it, pm = slot + 1; (6) the verdict and the info struct. NO log record, NO walk counter, NO clock (C-6, A5.3 K1). */
uint32_t usbh_ptr_pad_walk(uint32_t ws, uint32_t ifi, uint32_t len, usbh_padres_t *res)
{
    usbh_pipe_t *p = &S.s[ws].p[ifi];
    am_hid_sel_t info;
    am_pad_map_t scratch;
    am_hid_sel_verdict_t v;
    uint32_t i, k, fr = AM_HID_SEL_DRIVEN, frid = 0u, sl;
    uint16_t plen;
    uint8_t rw;

    res->verdict = AM_HID_SEL_LONG;
    res->app = AM_HID_SEL_NOAPP;
    res->ncoll = 0u;
    res->rid = 0u;
    res->ncand = 0u;
    res->slen = len;
    res->plen = 0u;
    res->f = 0u;
    res->mps = p->mps;
    res->prj = 0u;
    if (len > AM_HID_SEL_DESC_MAX) {
        return AM_HID_SEL_LONG;                           /* (1): the descriptor over 1,024 bytes (the request is at most USBH_BUF_CTL_LEN) */
    }
    for (i = 0u; i < len; i++) {
        P.src[i] = (uint8_t)usbh_buf8(ws, i);             /* (2) a bounded byte loop (K5) */
    }
    v = am_hid_select(P.src, (uint16_t)len, p->mps, &info, P.pj.replen);
    res->app = info.app;
    res->ncoll = info.ncoll;
    res->ncand = info.ncand;
    if (v != AM_HID_SEL_DRIVEN) {
        res->rid = v == AM_HID_SEL_MULTIPKT ? info.bad_rid : 0u;
        res->verdict = v;
        return v;
    }
    for (k = 0u; k < info.ncand; k++) {                   /* OP-5.4: in candidate order; the first that passes is DRIVEN */
        if (info.cand[k].refusal != AM_HID_SEL_DRIVEN) {
            if (fr == AM_HID_SEL_DRIVEN) {
                fr = info.cand[k].refusal;
                frid = info.cand[k].rid;
            }
            continue;
        }
        rw = 0u;
        if (am_hid_select_project(P.src, (uint16_t)len, &info, info.cand[k].rid, P.pj.proj, (uint16_t)AM_HID_SEL_DESC_MAX, &plen, &rw) != AM_HID_SEL_DRIVEN) {
            if (fr == AM_HID_SEL_DRIVEN) {
                fr = AM_HID_SEL_LONG;                     /* a projection over 1,024 bytes (C2-8 a) */
                frid = info.cand[k].rid;
            }
            continue;
        }
        res->prj |= rw;
        if (am_hid_descriptor_walk(P.pj.proj, plen, &scratch)) {
            res->rid = info.cand[k].rid;
            res->plen = plen;
            res->f = (scratch.hat.found ? 1u : 0u) | (scratch.axis_x.found ? 2u : 0u) | (scratch.axis_y.found ? 4u : 0u) | (scratch.button[0].found ? 8u : 0u)
                     | (scratch.button[1].found ? 16u : 0u);
            sl = usbh_pad_slot_alloc();
            if (sl == 0u) {
                res->verdict = AM_HID_SEL_POOLFULL;       /* the 8 slots are taken (R-USB-PAD-POOLFULL) */
                return AM_HID_SEL_POOLFULL;
            }
            usbh_pad_map_copy(&P.ps[sl - 1u].map, &scratch);
            p->pm = (uint8_t)sl;
            res->verdict = AM_HID_SEL_DRIVEN;
            return AM_HID_SEL_DRIVEN;
        }
    }
    res->verdict = fr != AM_HID_SEL_DRIVEN ? fr : AM_HID_SEL_STRUCT;
    res->rid = fr != AM_HID_SEL_DRIVEN ? frid : 0u;
    return res->verdict;
}
#endif

/* MJ-4.3, MJ-4.5, MJ-8.1: called once by core 3 right after usbh_kbd_init and before the first poll */
void usbh_ptr_init(uint64_t floor_period, uint64_t stat_period)
{
    uint32_t m, i, ml;
    const volatile uint8_t *src;

    P.enabled = 0u;
    P.pad_off = 1u;
    P.pt[PD_MAP] = 0u;
#ifdef AM_CORES_USB_PAD
    for (i = 0u; i < AM_HID_MOUNT_SLOTS; i++) {
        P.ps[i].used = 0u;                                /* OP-6.4: the pool empty; the generic path needs no ptt (OP-7.10) */
        P.ps[i].sw = 0u;
    }
    P.pd_comb = 0u;
    P.pd_sent = 0u;
    P.pd_dirty = 0u;
#endif
    if (!K.enabled) {
        return;                                          /* one wire, one set of tables' health: no tenant without the others */
    }
    P.enabled = 1u;
    P.first = 0u;
    P.pend_len = 0u;
    P.pad_sw_last = 0u;
    P.floor_period = floor_period;
    P.stat_period = stat_period;
    P.next_floor = 0u;
    P.next_stat = 0u;
    P.cb = usbh_ptr_cb_mout;                             /* the one address formed in the K range for the pointing glue (K3) */
    am_mouse_report_init(&P.mouse);
    am_hid_mount_init(&P.mmnt);
    am_hid_mount_init(&P.pmnt);
    m = __atomic_load_n(&S.cells->ptt.magic, __ATOMIC_ACQUIRE);
    if (m != USB_PTT_MAGIC) {
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_PTT, m, 0u, 0u, 0u, 0u);          /* the PAD is disabled; the mouse is not */
        return;
    }
    ml = S.cells->ptt.maplen;
    if (ml != (uint32_t)sizeof(am_pad_map_t)) {
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_PTT, 0xFFFF0000u | ml, 0u, 0u, 0u, 0u);
        return;
    }
    P.pad_off = 0u;
    P.pt[PD_MAP] = S.cells->ptt.state == 2u ? 2u : 1u;
    if (P.pt[PD_MAP] == 1u) {
        src = (const volatile uint8_t *)S.cells->ptt.map;
        for (i = 0u; i < (uint32_t)sizeof(am_pad_map_t); i++) {       /* MJ-4.6: a bounded byte loop, never an assignment of the struct through the cell */
            ((volatile uint8_t *)&P.map)[i] = src[i];
        }
    }
}

/* MJ-6.4, MJ-7.6, MJ-7.11: at E16, before the pipes are armed */
void usbh_ptr_mount(uint32_t ws, uint32_t pi)
{
    usbh_pipe_t *p = &S.s[ws].p[pi];
    usbh_pub_t r;

    if (!P.enabled) {
        return;
    }
    if (p->pk == 1u) {
        if (am_hid_mount_add(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {
            am_mouse_report_init(&P.mouse);
            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);
            P.first = 1u;
            r = usbh_ptr_finish(1u);
            P.pt[PT_MOUNT] += r.published;
            P.pt[PT_DROP] += r.dropped;
        }
    } else if (p->pk == 2u) {
#ifdef AM_CORES_USB_PAD
        usbh_pad_mount(p, ws, pi);                        /* OP-7.2, OP-7.10 */
#else
        if (P.pt[PD_MAP] == 2u) {                         /* MJ-7.11: the refused pad: 0x06 once, the tracker not added to */
            usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | PTR_DEV_UNSUPPORTED));
            r = usbh_ptr_finish(1u);
            P.pt[PD_UNSUP] += r.published;
            P.pt[PD_DROP] += r.dropped;
        } else if (am_hid_mount_add(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
            P.pad_sw_last = 0u;
            usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));
            r = usbh_ptr_finish(1u);
            P.pt[PD_MOUNT] += r.published;
            P.pt[PD_DROP] += r.dropped;
        }
#endif
    }
}

/* MJ-8.10 (5): a parked report is never fed after DEV_STATUS(0x00): emptied without feeding */
static void usbh_ptr_slot_drop(void)
{
    if (P.pend_len != 0u) {
        P.pend_len = 0u;
        P.pt[PT_PDROP]++;
    }
}

/* the unmount itself, no guard and no publication (the caller does both): returns the kind's frame count staged (0 or 1) */
static uint32_t usbh_ptr_unmount_one(usbh_pipe_t *p, uint32_t ws, uint32_t pi, uint32_t *kind)
{
    *kind = 0u;
#ifdef AM_CORES_USB_PAD
    if (p->pk != 1u) {
        return usbh_pad_unmount_one(p, ws, pi, kind);    /* OP-7.6: the pad pipes, and a classified pipe that never mounted */
    }
#endif
    if (p->pk == 1u && am_hid_mount_has(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {
        if (am_hid_mount_remove(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {
            am_mouse_report_init(&P.mouse);              /* the buttons and the residuals are forgotten */
            usbh_ptr_slot_drop();                        /* BEFORE the frame is staged */
            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_STATUS_DETACHED);
            *kind = 1u;
            return 1u;
        }
    } else if (p->pk == 2u && am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
        if (am_hid_mount_remove(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
            P.pad_sw_last = 0u;
            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);        /* no SW_STATE(0): the detach alone releases (MJ-7.10) */
            *kind = 2u;
            return 1u;
        }
    }
    return 0u;
}

/* MJ-6.9, MJ-7.10: the removal path's point (children first), a disarm and rule 1; the caller clears pk and held */
void usbh_ptr_unmount(uint32_t ws, uint32_t pi)
{
    usbh_pipe_t *p = &S.s[ws].p[pi];
    uint32_t kind;
    usbh_pub_t r;

#ifdef AM_CORES_USB_PAD
    if (!P.enabled) {
        usbh_pad_slot_free(p);                            /* a slot taken at E15 while the glue was not enabled (nothing was mounted) */
    }
#endif
    if (!P.enabled) {
        return;
    }
    if (usbh_ptr_unmount_one(p, ws, pi, &kind) != 0u) {
        r = usbh_ptr_finish(1u);
        if (kind == 1u) {
            P.pt[PT_UNMOUNT] += r.published;
            P.pt[PT_DROP] += r.dropped;
        } else {
            P.pt[PD_UNMOUNT] += r.published;
            P.pt[PD_DROP] += r.dropped;
        }
    }
#ifdef AM_CORES_USB_PAD
    if (kind == 3u) {
        usbh_pad_publish(PAD_NO_OWN);                     /* OP-7.6: another pad remains: the combined word recomputed and published under OP-7.5 */
    }
#endif
}

/* MJ-6.7 (a), MJ-7.7 (b): the first n bytes of the controller's buffer into a private array, THEN the caller re-arms (the re-armed TD reuses the buffer) */
static void usbh_ptr_copy(uint8_t *dst, uint32_t ws, uint32_t pi, uint32_t n)
{
    uint32_t i;

    for (i = 0u; i < n; i++) {
        dst[i] = (uint8_t)usbh_buf8(ws, USBH_BUF_RING(pi) + i);
    }
}

/* MJ-6.7 (e), MJ-8.10 (3): feed ONE mouse report (at most three frames, BTN then DX then DY), stage guard, publication, the counters from the result */
static void usbh_ptr_feed(const uint8_t *rep, uint32_t n)
{
    usbh_pub_t r;

    P.pt[PT_REP]++;
    am_mouse_report_feed(&P.mouse, rep, (uint16_t)n, P.cb, &S);
    r = usbh_ptr_finish(1u);
    P.pt[PT_FR] += r.published;
    P.pt[PT_DROP] += r.dropped;
}

/* MJ-6.7, MJ-7.7: after the count, the length and the civac of the report buffer, BEFORE the pipe's re-arm */
void usbh_ptr_report(uint32_t ws, uint32_t pi, uint32_t len)
{
    usbh_pipe_t *p = &S.s[ws].p[pi];
    uint8_t rep[64];
    uint32_t n, i;
    uint8_t sw;
    usbh_pub_t r;

    if (!P.enabled) {
        return;
    }
    if (p->pk == 1u) {
        if (len < AM_MOUSE_REPORT_MIN_LEN) {
            P.pt[PT_SHORT]++;
            return;
        }
        n = len < 8u ? len : 8u;
        usbh_ptr_copy(rep, ws, pi, n);
        if (!am_hid_mount_has(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {
            return;
        }
        if (P.pend_len != 0u) {                           /* MJ-8.10 (2): impossible with one mouse interface; a defect path: discarded un-fed, a FAIL in the reader */
            P.pt[PT_LOST]++;
        } else if (usbh_kbd_free() < PTR_NEED_MOUSE) {    /* MJ-8.5 (a): no room, no SEQ value spent: the report is PARKED whole, not discarded */
            for (i = 0u; i < n; i++) {
                P.pend[i] = rep[i];
            }
            P.pend_len = (uint8_t)n;
            P.pt[PT_PARK]++;
        } else {
            usbh_ptr_feed(rep, n);
        }
#ifdef USBH_HOST_FAKE
        if (usbp_seam != 0) {
            usbp_seam(1);                                 /* host only: core 0 drains between the room test and the arm decision (C-A) */
        }
#endif
        return;
    }
    if (p->pk == 2u) {
        if (len == 0u) {
            return;
        }
        n = len < 64u ? len : 64u;
        usbh_ptr_copy(rep, ws, pi, n);
        if (!am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {
            return;
        }
#ifdef AM_CORES_USB_PAD
        usbh_pad_report(p, rep, n);                       /* OP-7.3, OP-7.5: the pad is STATE: never discarded for room (amends MJ-8.5 (b)) */
        return;
#endif
        if (usbh_kbd_free() < PTR_NEED_PAD) {             /* MJ-8.5 (b): discarded un-fed; the named device restates its state 8 ms later */
            P.pt[PD_LOST]++;
            return;
        }
        P.pt[PD_REP]++;
        sw = am_pad_report_to_sw(&P.map, rep, (uint16_t)n);
        if ((uint32_t)sw != P.pad_sw_last) {              /* only on change (MJ-7.7 (f)) */
            P.pad_sw_last = sw;
            usbh_ptr_send(AM_PKT_SW_STATE, sw);
            r = usbh_ptr_finish(1u);
            P.pt[PD_CHG] += r.published;
            P.pt[PD_DROP] += r.dropped;
        }
    }
}

/* MJ-8.8: before usbh_dead's own publication; best effort (a group is published if the ring has room); never calls usbh_dead (K1) */
void usbh_ptr_dead(void)
{
    uint32_t w, k, kind, nm = 0u, np = 0u;
    usbh_pub_t r;

    if (!P.enabled) {
        return;
    }
    (void)usbh_kbd_stage_guard();                         /* an overrun group is discarded; no note, no usbh_dead */
    usbh_ptr_slot_drop();                                 /* BEFORE the unmount frames are staged (MJ-8.10 (5)) */
    for (w = 0u; w < USBH_SLOTS; w++) {
        for (k = 0u; k < USBH_PIPES; k++) {
            usbh_pipe_t *p = &S.s[w].p[k];
            if (p->pk != 0u) {
                if (usbh_ptr_unmount_one(p, w, k, &kind) != 0u) {
                    if (kind == 1u) {
                        nm++;
                    } else {
                        np++;
                    }
                }
                p->pk = 0u;
                p->held = 0u;
            }
        }
    }
#ifdef AM_CORES_USB_PAD
    for (w = 0u; w < USBH_SLOTS; w++) {
        for (k = 0u; k < USBH_PIPES; k++) {
            S.s[w].p[k].pm = 0u;                          /* OP-6.4: DEAD frees every slot, also a classified pipe's that never mounted */
        }
    }
    for (k = 0u; k < AM_HID_MOUNT_SLOTS; k++) {
        P.ps[k].used = 0u;
        P.ps[k].sw = 0u;
    }
    P.pd_comb = 0u;
    P.pd_sent = 0u;
    P.pd_dirty = 0u;
#endif
    r = usbh_kbd_publish();
    if (r.published != 0u) {
        P.pt[PT_UNMOUNT] += nm;
        P.pt[PD_UNMOUNT] += np;
    } else {
        P.pt[PT_DROP] += nm;
        P.pt[PD_DROP] += np;
    }
}

/* MJ-8.2: the arm decision of a pk != 0 pipe at the three arm sites; EVERY refusal is a hold (Gate 2 attempt 2, C-A), the refused pad aside */
int usbh_ptr_arm_ok(uint32_t ws, uint32_t pi)
{
    usbh_pipe_t *p = &S.s[ws].p[pi];
    uint32_t need;

    if (p->pk == 0u) {
        return 1;
    }
#ifdef AM_CORES_USB_PAD
    if (p->pk == 2u && P.pt[PD_MAP] == 2u && p->pm == 0u) {
        return 0;                                         /* MJ-7.11: the refused NAMED device (no slot) only; a generic pad's map comes from the walk (OP-7.10) */
    }
#else
    if (p->pk == 2u && P.pt[PD_MAP] == 2u) {
        return 0;                                         /* MJ-7.11: never armed, no held flag (usbh_pipe_arm refuses it too) */
    }
#endif
    need = p->pk == 1u ? PTR_NEED_MOUSE : PTR_NEED_PAD;
    if (usbh_kbd_free() >= need && !(p->pk == 1u && P.pend_len != 0u)) {
        p->held = 0u;
        return 1;
    }
    if (!p->held) {
        p->held = 1u;
        P.pt[p->pk == 1u ? PT_HOLD : PD_HOLD]++;
    }
    return 0;
}

/* every step of the worker, after the keyboard's: FIRST the parked report if 15 bytes now fit, THEN each held pk != 0 pipe whose need fits */
void usbh_ptr_hold_poll(void)
{
    uint8_t rep[8];
    uint32_t w, k, i, n;
    usbh_pub_t r;

    if (!P.enabled) {
        return;
    }
    if (P.pend_len != 0u && usbh_kbd_free() >= PTR_NEED_MOUSE) {
        n = P.pend_len;
        for (i = 0u; i < n; i++) {
            rep[i] = P.pend[i];
        }
        P.pend_len = 0u;
        P.pt[PT_REP]++;
        am_mouse_report_feed(&P.mouse, rep, (uint16_t)n, P.cb, &S);
        r = usbh_ptr_finish(1u);
        P.pt[PT_FR] += r.published;
        P.pt[PT_DROP] += r.dropped;
        P.pt[PT_UNPARK] += 1u;                            /* after the publisher's result */
        if (S.phase == USB_ST_DEAD) {
            return;
        }
    }
#ifdef AM_CORES_USB_PAD
    if (P.pd_dirty && usbh_kbd_free() >= PTR_NEED_PAD) {  /* OP-7.5: the deferred word, BEFORE any pipe is armed; px_flush counts every clearing (N2-7) */
        if (P.pd_comb != P.pd_sent) {
            usbh_ptr_send(AM_PKT_SW_STATE, P.pd_comb);
            r = usbh_ptr_finish(1u);
            P.pt[PD_CHG] += r.published;
            P.pt[PD_DROP] += r.dropped;
            P.pd_sent = P.pd_comb;
        }
        P.pd_dirty = 0u;
        P.px[PX_FLUSH]++;
        if (S.phase == USB_ST_DEAD) {
            return;
        }
    }
#endif
    for (w = 0u; w < USBH_SLOTS; w++) {
        if (!S.s[w].used) {
            continue;
        }
        for (k = 0u; k < USBH_PIPES; k++) {
            usbh_pipe_t *p = &S.s[w].p[k];
            if (p->pk != 0u && p->held && !(p->pk == 1u && P.pend_len != 0u)
                && usbh_kbd_free() >= (p->pk == 1u ? PTR_NEED_MOUSE : PTR_NEED_PAD)) {
                p->held = 0u;
                usbh_pipe_arm(w, k);
            }
        }
    }
}

/* MJ-6.5: the two timed duties of the MOUSE, from the worker's step, never from a completion; `now` is the counter's value (no clock is read here) */
void usbh_ptr_tick(uint64_t now)
{
    usbh_pub_t r;

    if (!P.enabled || am_hid_mount_count(&P.mmnt) == 0u) {
        return;
    }
    if (P.first) {                                        /* the first call after a mount: both deadlines one period on, nothing emitted */
        P.first = 0u;
        P.next_floor = now + P.floor_period;
        P.next_stat = now + P.stat_period;
        return;
    }
    if ((int64_t)(now - P.next_floor) >= 0) {
        if (usbh_kbd_free() < PTR_TIMED_NEED) {           /* N-3: deferred, the deadline NOT advanced */
            P.pt[PT_DEFER]++;
        } else {
            P.next_floor = now + P.floor_period;
            am_mouse_report_floor(&P.mouse, P.cb, &S);
            r = usbh_ptr_finish(1u);
            P.pt[PT_FLOOR] += r.published;
            P.pt[PT_DROP] += r.dropped;
            if (S.phase == USB_ST_DEAD) {
                return;                                   /* N-11: after usbh_dead the tick returns at once */
            }
        }
    }
    if ((int64_t)(now - P.next_stat) >= 0) {
        if (usbh_kbd_free() < PTR_TIMED_NEED) {
            P.pt[PT_DEFER]++;
        } else {
            P.next_stat = now + P.stat_period;
            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);
            r = usbh_ptr_finish(1u);
            P.pt[PT_STAT] += r.published;
            P.pt[PT_DROP] += r.dropped;
        }
    }
}
