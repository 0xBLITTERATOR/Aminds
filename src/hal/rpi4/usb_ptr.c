/*
 * usb_ptr.c - R0574 (ADR-0090 Amendment A4, ADR-0093 Amendment A1, both RATIFIED by Francesco 2026-11-26, "a: ratifico (Recommended)"; N-3 RATIFIED 2026-11-29;
 * releases/R0574_USB_Mouse_Joystick/specs/usb_mouse_joystick.md revision 3, sections 5-8 and 21): THE VIRTUAL MCU'S POINTING AND SWITCH HALVES on core 3 - the glue that runs the
 * mouse converter (am_mouse_report) and the pad decoder (am_pad_report) on a boot mouse's and the Competition Pro's reports and hands their 5-byte frames to core 0 on
 * R0573's virtual wire, through R0573's packetizer (one SEQ stream) and R0573's stage and publisher (usb_kbd.c).
 * Built only with AMINDS_USB_PTR (macro AM_CORES_USB_PTR), in the K RANGE of ADR-0090 A3 as extended by A4.2:
 * no static storage (K4: every datum is in usbh_state.ptr), ONE callback address formed, in usbh_ptr_init (K3), no clock and no hardware accessor (the tick receives `now`),
 * no call but the glue's, the units' and the closed list of K1 (usbh_log, usbh_job_push, usbh_job_queued, usbh_pipe_arm, usbh_buf8, usbh_dead) plus the three extern helpers of usb_kbd.o.
 * Every extern function of the file is named usbh_ptr_* (MJ-2).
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

/* MJ-4.3, MJ-4.5, MJ-8.1: called once by core 3 right after usbh_kbd_init and before the first poll */
void usbh_ptr_init(uint64_t floor_period, uint64_t stat_period)
{
    uint32_t m, i, ml;
    const volatile uint8_t *src;

    P.enabled = 0u;
    P.pad_off = 1u;
    P.pt[PD_MAP] = 0u;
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
    if (p->pk == 2u && P.pt[PD_MAP] == 2u) {
        return 0;                                         /* MJ-7.11: never armed, no held flag (usbh_pipe_arm refuses it too) */
    }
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
