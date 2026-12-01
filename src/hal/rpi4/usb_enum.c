/*
 * usb_enum.c - R0568 (ADR-0090 D8, D10-D13; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment A1 RATIFIED
 * 2026-11-24; Amendment A2 RATIFIED 2026-11-25; spec revision 6, 6.5, 6.6, 6.8, 6.10, 6.11, 6.13): chapter 9 - the op engine (commands,
 * control transfers and their recovery), the job engine (enumeration E1-E16, removal, the interrupt pipe's reset), the root ports, the
 * debounce. Model in force: Opus 5.5.
 * Revision 6 (A2): rule 1, H9r (a connection change reading connected and NOT enabled on a port with a live child is a detach then an
 * attach; enabled: note cconn, the child kept), the slot-free J_ENUM after rule 1's removal only, the late drop, the idempotent removal;
 * rule 2 (behind a TT a STALL on the report descriptor waits for the disconnect); four HID interfaces, 512-byte report areas (mpsmax,
 * ifmax); the ifx records at E16; the epst snapshots (6.13).
 * Built only with AMINDS_USB_HOST (spec 2). The rule set U1-U12 (ADR-0090 D4) binds this unit: see usb_host.h.
 *
 * THE ONE AGENT [CONV, inside spec 6.6's "one device past E3 at a time"]: the worker runs ONE job at a time from a FIFO queue
 * (enumeration of a port, a hub's status change, a removal, an interrupt pipe's reset); a job advances when its one pending operation
 * completes (a command, a control transfer, a timer, a root-port reset, a hub's status bit). The default-address token (E1a) is therefore
 * held by at most one job, from E1a to E8, by construction; an abandonment that holds it disables the port FIRST (C2-5).
 */
#include <stdint.h>
#include <stddef.h>
#include "usb_host.h"
#include "usb_host_hw.h"
#include "usb_cells.h"

#define S usbh_state
#define C (usbh_state.cur)

static usbh_slot_t *slot(uint32_t ws) { return &S.s[ws]; }

static uint32_t usbh_spg(uint32_t ws, uint32_t k) { return USBH_PG_SLOT0 + ws * USBH_SLOT_PAGES + k; }

uint32_t usbh_buf8(uint32_t ws, uint32_t off)
{
    return ((volatile uint8_t *)usbh_pg(usbh_spg(ws, USBH_SPG_BUF)))[off];
}

static uint32_t usbh_buf16(uint32_t ws, uint32_t off)
{
    return usbh_buf8(ws, off) | usbh_buf8(ws, off + 1u) << 8;
}

/* ---- the op engine ------------------------------------------------------------------------------------------------------- */
void usbh_op_cmd(uint32_t i, const uint32_t t[4])
{
    usbh_op_t *o = &S.o[i];

    o->kind = OP_CMD;
    o->done = 0u;
    o->cmdwait = 1u;
    o->code = 0u;
    (void)usbh_cmd_issue(t);
}

void usbh_op_timer(uint32_t i, uint32_t ms)
{
    S.o[i].kind = OP_TIMER;
    S.o[i].done = 0u;
    S.o[i].deadline = usbh_hw_now() + usbh_ms(ms);
}

static void usbh_xfer_cmd(uint32_t i, uint32_t type, uint64_t pa, uint32_t dci, uint32_t phase)
{
    usbh_op_t *o = &S.o[i];
    uint32_t t[4];

    usbh_trb_cmd(t, type, pa, slot(o->ws)->id, dci, 0u, 0u);
    o->phase = (uint8_t)phase;
    o->cmdwait = 1u;
    (void)usbh_cmd_issue(t);
}

static void usbh_xfer_setdq(uint32_t i)                  /* Set TR Dequeue to the next free TRB, the ring's own cycle (D7.6) */
{
    usbh_slot_t *d = slot(S.o[i].ws);

    usbh_xfer_cmd(i, T_SETTRDQ, usbh_ring_enq_pa(&d->ep0) | d->ep0.cyc, 1u, X_SETDQ);
}

/* the TT quirk (D7.6): before the doorbell of a control TD to a FS device on an internal-hub port, when w50 < 0x0138C0 */
#ifdef AM_CORES_USB_KBD
static inline __attribute__((always_inline)) void tt_quirk(usbh_slot_t *d)   /* R0573: two callers now (usbh_ctl_begin_out); inlined as when it had one, so no clone leaves the worker range (U3) */
#else
static void tt_quirk(usbh_slot_t *d)
#endif
{
    uint64_t t0, next;
    uint32_t mf;

    if (S.cells->ctl.w50 >= USBH_TT_W50 || d->cls != USBH_SPD_FS || d->route == 0u || (d->route >> 4) != 0u) {
        return;
    }
    t0 = usbh_hw_now();
    next = t0;
    for (;;) {
        uint64_t t = usbh_hw_now();
        if (t >= next) {
            mf = usbh_rd(S.rt + XR_MFINDEX);
            if (usbh_mfindex_ok(mf) || S.guard != 0u) {
                return;
            }
            if (t - t0 >= usbh_us(USBH_TTQ_MAX_US)) {
                S.ttq++;
                return;
            }
            next = t + usbh_us(USBH_TTQ_STEP_US);
        }
    }
}

/* a control transfer on ws's EP0 (spec 6.5): Setup (its cycle written last), Data IN when wLength > 0, Status (IOC) */
void usbh_ctl_begin(uint32_t i, uint32_t ws, uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen)
{
    usbh_op_t *o = &S.o[i];
    usbh_slot_t *d = slot(ws);
    uint32_t t[4], defer;
    uint64_t buf = usbh_pg_pa(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_CTL;

    o->kind = OP_XFER;
    o->phase = X_RUN;
    o->ws = (uint8_t)ws;
    o->done = 0u;
    o->code = 0u;
    o->cmdwait = 0u;
    o->dresid = 0u;
    o->wlen = wlen;
    o->has_data = wlen != 0u;
#ifdef AM_CORES_USB_KBD
    o->dout = 0u;
#endif
    usbh_trb_setup(t, bmrt, breq, wval, widx, wlen, 0u);
    o->setup_pa = usbh_ring_put(&d->ep0, t, 1, &defer);
    o->data_pa = 0u;
    if (wlen != 0u) {
        usbh_trb_data(t, buf, wlen, 0u);
        o->data_pa = usbh_ring_put(&d->ep0, t, 0, NULL);
    }
    usbh_trb_status(t, wlen != 0u, 0u);
    o->status_pa = usbh_ring_put(&d->ep0, t, 0, NULL);
    if (wlen != 0u) {
        usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_CTL / 4u, wlen);   /* the IN buffer civac'd BEFORE the doorbell */
    }
    usbh_ring_commit(&d->ep0, defer);
    tt_quirk(d);
    o->deadline = usbh_hw_now() + usbh_ms(usbh_ctl_bound_ms(d->is_hub, wlen, d->mps0));
    usbh_doorbell(d->id, 1u);
}

#ifdef AM_CORES_USB_KBD
/* R0573 (KB-7.6): a control request with a one-packet OUT data stage in immediate data: Setup (TRT OUT), Data (IDT, DIR OUT), Status (DIR IN, IOC);
 * no buffer, no civac (the data is in the TRB, which the ring commit cleans like every TRB) */
void usbh_ctl_begin_out(uint32_t i, uint32_t ws, uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, const uint8_t *data8, uint32_t wlen)
{
    usbh_op_t *o = &S.o[i];
    usbh_slot_t *d = slot(ws);
    uint32_t t[4], defer;

    o->kind = OP_XFER;
    o->phase = X_RUN;
    o->ws = (uint8_t)ws;
    o->done = 0u;
    o->code = 0u;
    o->cmdwait = 0u;
    o->dresid = 0u;
    o->wlen = 0u;                                        /* no IN buffer: the success branch's civac does not run */
    o->has_data = 1u;
    o->dout = 1u;
    usbh_trb_setup_out(t, bmrt, breq, wval, widx, wlen, 0u);
    o->setup_pa = usbh_ring_put(&d->ep0, t, 1, &defer);
    usbh_trb_data_imm(t, data8, wlen, 0u);
    o->data_pa = usbh_ring_put(&d->ep0, t, 0, NULL);
    usbh_trb_status(t, 0, 0u);                           /* DIR IN, IOC */
    o->status_pa = usbh_ring_put(&d->ep0, t, 0, NULL);
    usbh_ring_commit(&d->ep0, defer);
    tt_quirk(d);
    o->deadline = usbh_hw_now() + usbh_ms(usbh_ctl_bound_ms(d->is_hub, wlen, d->mps0));
    usbh_doorbell(d->id, 1u);
}
#endif

/* a command completion for the op that waits on it (the inner op first: its outer one waits on it) */
void usbh_enum_cce(uint32_t cc, uint32_t slot_id, uint64_t trb_pa)
{
    uint32_t i, k;
    usbh_op_t *o;

    (void)trb_pa;
    for (k = 0u; k < 2u; k++) {
        i = 1u - k;
        o = &S.o[i];
        if (!o->cmdwait) {
            continue;
        }
        o->cmdwait = 0u;
        o->slot_ret = slot_id;
        if (o->kind == OP_CMD) {
            o->code = (uint8_t)cc;
            o->done = 1u;
        } else if (o->kind == OP_XFER) {
            if (o->phase == X_RESETEP) {
                usbh_slot_t *d = slot(o->ws);
                if (i == 0u && d->tt_id != 0u) {
                    o->phase = X_CTT;                    /* ClearTTBuffer to the parent HS hub (H12), a STALL included (C2-7) */
                    usbh_ctl_begin(1u, d->tt_ws, RT_H2D_CLS_OTH, RQ_CLEAR_TT_BUFFER,
                                   usbh_ctt_wvalue(0u, d->addr, 0u, o->fail_dir), 1u, 0u);
                } else {
                    usbh_xfer_setdq(i);
                }
            } else if (o->phase == X_STOP) {
                usbh_xfer_setdq(i);
            } else if (o->phase == X_SETDQ) {
                o->done = 1u;
            }
        }
        return;
    }
}

static int usbh_halting(uint32_t cc)
{
    return cc == CC_STALL || cc == CC_TRANSACTION || cc == CC_SPLIT || cc == CC_BABBLE || cc == CC_TRB || cc == CC_DATA_BUF;
}

static void usbh_pipe_event(uint32_t ws, uint32_t pi, uint32_t cc, uint32_t resid)
{
    usbh_slot_t *d = slot(ws);
    usbh_pipe_t *p = &d->p[pi];
    uint32_t bm;

    if (!p->armed) {
        return;
    }
    p->armed = 0u;
    p->cc = (uint8_t)cc;
    if (cc == CC_SUCCESS || cc == CC_SHORT) {
        d->xfer++;
        p->n++;
        p->len = p->mps > resid ? p->mps - resid : 0u;
        usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_RING(pi) / 4u, p->mps);
        if (d->is_hub && pi == 0u) {
            bm = usbh_buf8(ws, USBH_BUF_A) | (p->len > 1u ? usbh_buf8(ws, USBH_BUF_A + 1u) << 8 : 0u);
            usbh_hub_int(ws, bm);
        } else {
#ifdef AM_CORES_USB_KBD
            if (p->kbd) {
                usbh_kbd_report(ws, pi, p->len);         /* KB-6.4: after the count, length and civac, BEFORE the re-arm (copy, then re-arm) */
                if (S.phase == USB_ST_DEAD) {
                    return;                              /* the stage guard declared DEAD: no TRB, no doorbell after the controller was stopped */
                }
                (void)usbh_kbd_arm_ok(ws, pi);
            }
#endif
#ifdef AM_CORES_USB_PTR
            if (p->pk) {
                usbh_ptr_report(ws, pi, p->len);         /* MJ-6.7, MJ-7.7: after the count, length and civac, BEFORE the re-arm (copy, then re-arm) */
                if (S.phase == USB_ST_DEAD) {
                    return;                              /* the stage guard declared DEAD: no TRB, no doorbell */
                }
                (void)usbh_ptr_arm_ok(ws, pi);
            }
#endif
            usbh_pipe_arm(ws, pi);
        }
        return;
    }
    if (cc == CC_STOPPED || cc == CC_STOPPED + 1u) {
        return;                                          /* our own Stop Endpoint (removal) */
    }
    S.errors++;
    if (cc == CC_MISSED) {
#ifdef AM_CORES_USB_KBD
        (void)usbh_kbd_arm_ok(ws, pi);
#endif
#ifdef AM_CORES_USB_PTR
        (void)usbh_ptr_arm_ok(ws, pi);
#endif
        usbh_pipe_arm(ws, pi);                           /* counted only, no halt */
        return;
    }
    if (!usbh_job_queued(J_EPRESET, ws, pi)) {
        usbh_job_push(J_EPRESET, ws, pi, cc);
    }
}

void usbh_enum_xfer_event(uint32_t ws, uint32_t dci, uint32_t cc, uint32_t resid, uint64_t trb_pa)
{
    uint32_t i, k;
    usbh_op_t *o;
    usbh_slot_t *d = slot(ws);

    if (dci != 1u) {
        for (k = 0u; k < USBH_PIPES; k++) {
            if (d->p[k].dci == dci) {
                usbh_pipe_event(ws, k, cc, resid);
                return;
            }
        }
        S.late++;
        return;
    }
    for (k = 0u; k < 2u; k++) {
        i = 1u - k;
        o = &S.o[i];
        if (o->kind != OP_XFER || o->ws != ws || o->phase != X_RUN) {
            continue;
        }
        if (cc == CC_SUCCESS && trb_pa == o->status_pa) {
            o->code = CC_SUCCESS;
            o->done = 1u;
            if (o->wlen != 0u) {                         /* the buffer civac'd, then read (spec 6.5) */
                usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_CTL / 4u, o->wlen);
            }
        } else if (cc == CC_SHORT && trb_pa == o->data_pa) {
            o->dresid = resid;                           /* the Status bound starts at once */
            o->deadline = usbh_hw_now() + usbh_ms(USBH_STATUS_MS);
        } else if (cc != CC_SUCCESS && cc != CC_SHORT) {
            o->code = (uint8_t)cc;
#ifdef AM_CORES_USB_KBD
            o->fail_dir = (uint8_t)(trb_pa == o->data_pa ? (o->dout ? 0u : 1u) : (trb_pa == o->status_pa ? (o->has_data ? o->dout : 1u) : 0u));   /* KB-7.6: the direction of the stage that failed */
#else
            o->fail_dir = (uint8_t)(trb_pa == o->data_pa ? 1u : (trb_pa == o->status_pa ? (o->has_data ? 0u : 1u) : 0u));
#endif
            if (usbh_halting(cc)) {
                usbh_xfer_cmd(i, T_RESETEP, 0u, 1u, X_RESETEP);
            } else {
                usbh_xfer_cmd(i, T_STOPEP, 0u, 1u, X_STOP);
            }
        }
        return;
    }
    if (cc != CC_STOPPED && cc != CC_STOPPED + 1u) {
        S.late++;
    }
}

/* the deadlines of the ops, the inner op's completion, the debounce timers */
void usbh_enum_timers(void)
{
    uint32_t i, p;
    usbh_op_t *o;
    uint64_t now = usbh_hw_now();

    for (i = 0u; i < 2u; i++) {
        o = &S.o[i];
        if (o->done || o->kind == OP_NONE) {
            continue;
        }
        if (o->kind == OP_XFER && o->phase == X_RUN && now >= o->deadline) {
            o->code = CC_TIMEOUT;
            usbh_xfer_cmd(i, T_STOPEP, 0u, 1u, X_STOP);       /* Stop Endpoint, Set TR Dequeue past the Status TRB, the step's retry */
        } else if ((o->kind == OP_TIMER || o->kind == OP_RRESET || o->kind == OP_HUBBIT) && now >= o->deadline) {
            o->code = CC_TIMEOUT;
            o->done = 1u;
        }
    }
    if (S.o[0].kind == OP_XFER && S.o[0].phase == X_CTT && S.o[1].done) {
        S.o[1].kind = OP_NONE;
        S.o[1].done = 0u;
        usbh_xfer_setdq(0u);
    }
    for (p = 1u; p <= USBH_RPORTS; p++) {
        if (S.rp[p].deb && now >= S.rp[p].deb_end) {
            S.rp[p].deb = 0u;
            if (S.rp[p].conn && !S.rp[p].queued && S.rp[p].child == USBH_NONE8) {
                S.rp[p].queued = 1u;
                usbh_job_push(J_ENUM, USBH_NONE8, p, 0u);
            }
        }
    }
}

/* ---- ports: a connection change, root or hub (spec 6.10, E1) -------------------------------------------------------------- */
usbh_hport_t *usbh_hport(uint32_t pref)
{
    if (pref & USBH_PREF_HUB) {
        return &S.s[(pref >> 8) & 0x7Fu].hp[pref & 0xFFu];
    }
    return &S.rp[pref];
}

/* IDEMPOTENCE (A2.1, review C-1): no J_REMOVE is queued for a child whose J_REMOVE is queued or is the running job */
static int usbh_rm_pending(uint32_t ws)
{
    return usbh_job_queued(J_REMOVE, ws, 0u) || (C.kind == J_REMOVE && C.ws == ws);
}

/* the child below a port treated as detached (H10; and rule 1's first half): an enumeration in progress on the port aborted (E15's
 * wait then ends rd=dropped), else the child's removal queued, reason detach */
static void usbh_port_detach(uint32_t pref, usbh_hport_t *h, uint32_t rule1)
{
    if (C.kind == J_ENUM && C.pref == pref) {
        C.abort = 1u;
        if (rule1 && C.ws != USBH_NONE8) {
            slot(C.ws)->rule1 = 1u;
        }
    }
    if (h->child != USBH_NONE8 && !(C.kind == J_ENUM && C.pref == pref) && !usbh_rm_pending(h->child)) {
        usbh_job_push(J_REMOVE, h->child, 0u, USBH_GONE_DETACH);
        if (rule1) {
            slot(h->child)->rule1 = 1u;
        }
    }
}

void usbh_port_change(uint32_t pref, uint32_t connected, uint32_t enabled, uint32_t st, uint32_t ch)
{
    usbh_hport_t *h = usbh_hport(pref);
    uint64_t now = usbh_hw_now();

    usbh_log(USBH_REC_PORT, USBH_NONE8, pref, st, ch, connected ? USBH_PEV_CONNECT : USBH_PEV_DISCONNECT, 0u, 0u);
    if (connected) {
        if (h->child != USBH_NONE8) {
            if (enabled) {
                /* H9r, enabled: the change cannot follow a disconnect since the port's last reset (PORT_ENABLE / PED is set only by a
                 * reset and cleared by a disconnect: USB 2.0 §11.24.2.7.1.2, PDF p.456; xHCI Table 5-27, p.372): a change left from
                 * before that reset - cleared by the caller, a note, the child kept */
                usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_CCONN, pref & 0xFFu, 0u, 0u, 0u, 0u);
                return;
            }
            /* H9r, RULE 1 (A2.1): connected and not enabled with a live child - a detach (the child removed, reason detach), then the
             * attach below (C_PORT_CONNECTION: "set ... because of an attach or detach detect event", §11.24.2.7.2.1, PDF p.459) */
            usbh_port_detach(pref, h, 1u);
        }
        h->conn = 1u;
        h->deb = 1u;
        h->deb_end = now + usbh_ms(USBH_DEBOUNCE_MS);    /* E1: a disconnect within it restarts it on the next connect */
        return;
    }
    h->conn = 0u;
    if (h->deb) {
        h->deb = 0u;
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_DEBOUNCE, pref, 0u, 0u, 0u, 0u);
    }
    usbh_port_detach(pref, h, 0u);
}

/* ---- the interrupt pipes (spec 6.8) ------------------------------------------------------------------------------------- */
void usbh_pipe_arm(uint32_t ws, uint32_t pi)
{
    usbh_slot_t *d = slot(ws);
    usbh_pipe_t *p = &d->p[pi];
    uint32_t t[4], off = USBH_BUF_RING(pi);

    if (p->dci == 0u || p->disarmed || p->armed || !d->used || d->removing) {
        return;
    }
#ifdef AM_CORES_USB_KBD
    if (p->held) {
        return;                                          /* KB-6.9: a held keyboard pipe is armed by usbh_kbd_hold_poll once the ring has room */
    }
#endif
#ifdef AM_CORES_USB_PTR
#ifdef AM_CORES_USB_PAD
    if (p->pk == 2u && S.ptr.pt[PD_MAP] == 2u && p->pm == 0u) {
        return;                                          /* MJ-7.11 under R0576 (OP-7.10): the refused NAMED device only (no slot); a generic pad's map is its own walk's */
    }
#else
    if (p->pk == 2u && S.ptr.pt[PD_MAP] == 2u) {
        return;                                          /* MJ-7.11: the refused pad is never armed (usbh_ptr_arm_ok returns 0 and sets no held flag) */
    }
#endif
#endif
    usbh_trb_normal(t, usbh_pg_pa(usbh_spg(ws, USBH_SPG_BUF)) + off, p->mps, 0u);
    (void)usbh_ring_put(&p->r, t, 0, NULL);
    usbh_hw_clean(usbh_pg(p->r.pg), USBH_RING_TRBS * USBH_TRB_BYTES);
    usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + off / 4u, p->mps);
    p->armed = 1u;
    usbh_doorbell(d->id, p->dci);
}

/* ---- 6.13 THE EPST SNAPSHOTS (A2.4 (2); THE SESSION'S CHOICE (A2-iii)) ------------------------------------------------------- */
/* every interrupt pipe of every used, configured slot, in slot then ring order: the Output Endpoint Context civac'd (D6.2's rule for
 * controller-written memory), then one epst record {slot, DCI, EP State (dword 0 bits 2:0, xHCI Table 6-8, p.413), the ring's enqueue
 * index, n, the last completion code, the TR Dequeue Pointer's low dword (dword 2 & ~0xF, p.416) AS INFORMATION ONLY: undefined unless
 * EP State is 2 or 3, Table 6-10, p.416}. Core 3 only; no MMIO read (the context is DMA memory) */
void usbh_epst_snapshot(void)
{
    uint32_t w, k;
    volatile uint32_t *c;

    for (w = 0u; w < USBH_SLOTS; w++) {
        usbh_slot_t *d = &S.s[w];
        if (!d->used || !d->configured) {
            continue;
        }
        for (k = 0u; k < USBH_PIPES; k++) {
            usbh_pipe_t *p = &d->p[k];
            if (p->dci == 0u) {
                continue;
            }
            c = usbh_ctx(w, 0u, p->dci);
            usbh_hw_civac(c, S.ctxsz);
            usbh_log(USBH_REC_EPST, w, p->dci | (c[0] & 7u) << 8, c[2] & ~0xFu, p->r.idx, p->n, p->cc, 0u);
        }
    }
}

/* ---- the contexts (D10; spec 6.6 E5, E9, E13) ------------------------------------------------------------------------- */
static void usbh_ctx_clear_in(uint32_t ws)
{
    volatile uint32_t *p = usbh_pg(usbh_spg(ws, USBH_SPG_IN));
    uint32_t i;

    for (i = 0u; i < USBH_PW; i++) {
        p[i] = 0u;
    }
}

static void usbh_ctx_slot(uint32_t ws, uint32_t entries, uint32_t hubf)
{
    usbh_slot_t *d = slot(ws);
    volatile uint32_t *sc = usbh_ctx(ws, 1u, 0u);

    sc[0] = usbh_slot_dw0(d->route, d->sctx, hubf, 0u, entries);
    sc[1] = usbh_slot_dw1(d->root, hubf ? d->nports : 0u);
    sc[2] = usbh_slot_dw2(d->tt_id, d->tt_port, (hubf && d->cls == USBH_SPD_HS) ? d->ttt : 0u);
    sc[3] = 0u;
}

static void ctx_ep(uint32_t ws, uint32_t dci, uint32_t type, uint32_t mps, uint32_t ival, const usbh_ring_t *r, uint32_t avg)
{
    volatile uint32_t *e = usbh_ctx(ws, 1u, dci);
    uint32_t v[5], i;

    usbh_ep_ctx(v, type, mps, ival, usbh_pg_pa(r->pg) + (uint64_t)r->idx * USBH_TRB_BYTES, r->cyc, avg);
    for (i = 0u; i < 5u; i++) {
        e[i] = v[i];
    }
}

static void usbh_ctx_icc(uint32_t ws, uint32_t add)
{
    volatile uint32_t *icc = usbh_pg(usbh_spg(ws, USBH_SPG_IN));

    icc[0] = 0u;
    icc[1] = add;
}

static void usbh_ctx_clean_in(uint32_t ws)
{
    usbh_hw_clean(usbh_pg(usbh_spg(ws, USBH_SPG_IN)), 33u * S.ctxsz);
}

/* E5: the slot's pages zeroed and civac'd; the Input Context A0 = A1 = 1; DCBAA[slot id] = the Output Device Context */
static void usbh_enum_e5(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);
    volatile uint32_t *dc = usbh_pg(USBH_PG_DCBAA);
    uint64_t out = usbh_pg_pa(usbh_spg(ws, USBH_SPG_OUT));

    usbh_zero_pages(usbh_spg(ws, 0u), USBH_SLOT_PAGES);
    usbh_ring_init(&d->ep0, usbh_spg(ws, USBH_SPG_EP0));
    usbh_ctx_clear_in(ws);
    usbh_ctx_icc(ws, ICC_A0 | ICC_A1);
    usbh_ctx_slot(ws, 1u, 0u);
    ctx_ep(ws, 1u, EP_TYPE_CTRL, d->mps0, 0u, &d->ep0, 8u);
    usbh_ctx_clean_in(ws);
    dc[2u * d->id] = (uint32_t)out;
    dc[2u * d->id + 1u] = (uint32_t)(out >> 32);
    usbh_hw_clean(dc + 2u * d->id, 8u);
}

/* ---- records -------------------------------------------------------------------------------------------------------- */
static void usbh_err_rec(uint32_t ws, uint32_t step, uint32_t cc, uint32_t try_, uint32_t act)
{
    S.errors++;
    usbh_log(USBH_REC_ERR, ws, step, cc, try_, act, 0u, 0u);
}

void usbh_dev_records(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);
    uint32_t k;

    usbh_log(USBH_REC_DEV, ws, d->vid, d->pid | (uint32_t)d->bcd << 16, d->route | (uint32_t)d->cls << 20 | (uint32_t)d->root << 24,
             d->parent | (uint32_t)d->pport << 8 | (uint32_t)d->addr << 16 | (uint32_t)d->id << 24,
             d->dclass[0] | (uint32_t)d->dclass[1] << 8 | (uint32_t)d->dclass[2] << 16,
             d->mps0 | (uint32_t)d->cfgval << 8 | (uint32_t)d->cfglen << 16);
    for (k = 0u; k < USBH_PIPES; k++) {
        usbh_pipe_t *p = &d->p[k];
        if (p->dci == 0u) {
            continue;
        }
        usbh_log(USBH_REC_IF, ws, p->ifn, p->cls[0] | (uint32_t)p->cls[1] << 8 | (uint32_t)p->cls[2] << 16,
                 p->epaddr | (uint32_t)p->mps << 8, p->bint | (uint32_t)p->ival << 8 | (k + 1u) << 16 | (uint32_t)d->hce_cc << 24,
                 0u, 0u);
    }
    if (d->is_hub) {
        return;                                          /* ifx: non-hub devices only (A2.4 (1)) */
    }
    for (k = 0u; k < d->nifx && k < USBH_IFX; k++) {     /* A6: after the if records, one ifx per alternate-0 interface not armed */
        usbh_ifx_t *x = &d->ifx[k];
        usbh_log(USBH_REC_IFX, ws, x->ifn | (uint32_t)x->neps << 8, x->cls[0] | (uint32_t)x->cls[1] << 8 | (uint32_t)x->cls[2] << 16,
                 x->ep | (uint32_t)x->attr << 8 | (uint32_t)x->bint << 16, x->mps, 0u, 0u);
    }
}

/* ---- the slot map ------------------------------------------------------------------------------------------------------ */
static uint32_t usbh_ws_alloc(uint32_t id)
{
    uint32_t i, k;
    volatile uint8_t *z;

    if (id == 0u || id > USBH_SLOTS) {                   /* Slot IDs 1..MaxSlotsEn (p.96); above 8 refused */
        return USBH_NONE8;
    }
    for (i = 0u; i < USBH_SLOTS; i++) {
        if (!S.s[i].used) {
            z = (volatile uint8_t *)&S.s[i];
            for (k = 0u; k < sizeof S.s[i]; k++) {
                z[k] = 0u;
            }
            for (k = 0u; k <= USBH_HPORTS; k++) {
                S.s[i].hp[k].child = USBH_NONE8;
            }
            S.s[i].used = 1u;
            S.s[i].id = (uint8_t)id;
            S.s[i].parent = USBH_NONE8;
            S.idmap[id] = (uint8_t)i;
            return i;
        }
    }
    return USBH_NONE8;
}

static void usbh_drop_add(uint32_t vidpid);

static void usbh_ws_free(uint32_t ws, uint32_t reason)
{
    usbh_slot_t *d = slot(ws);
    volatile uint32_t *dc = usbh_pg(USBH_PG_DCBAA);

#ifdef AM_CORES_USB_KBD
    {
        uint32_t kp;                                     /* KB-9.1: each keyboard pipe unmounted after the endpoints were stopped, before the slot is freed */
        for (kp = 0u; kp < USBH_PIPES; kp++) {
            if (d->p[kp].kbd) {
                usbh_kbd_unmount(ws, kp);
                d->p[kp].kbd = 0u;
                d->p[kp].held = 0u;
            }
        }
    }
#endif
#ifdef AM_CORES_USB_PTR
    {
        uint32_t pp;                                     /* MJ-6.9, MJ-7.10: each mouse and pad pipe unmounted at the same point, children first */
        for (pp = 0u; pp < USBH_PIPES; pp++) {
#ifdef AM_CORES_USB_PAD
            if (d->p[pp].pk == 0u && d->p[pp].pm != 0u) {
                usbh_ptr_unmount(ws, pp);                /* OP-6.4: a pipe classified at E15 and never mounted frees its slot at removal, whatever pk */
            }
#endif
            if (d->p[pp].pk) {
                usbh_ptr_unmount(ws, pp);
                d->p[pp].pk = 0u;
                d->p[pp].held = 0u;
            }
        }
    }
#endif
    dc[2u * d->id] = 0u;
    dc[2u * d->id + 1u] = 0u;
    usbh_hw_clean(dc + 2u * d->id, 8u);
    usbh_zero_pages(usbh_spg(ws, 0u), USBH_SLOT_PAGES);
    usbh_log(USBH_REC_GONE, ws, reason, d->xfer, 0u, 0u, 0u, 0u);
    if (d->counted) {
        if (d->is_hub) {
            S.nhub--;
        } else {
            S.ndev--;
        }
    }
    if (d->parent == USBH_NONE8) {
        if (S.rp[d->root].child == ws) {
            S.rp[d->root].child = USBH_NONE8;
        }
    } else if (S.s[d->parent].hp[d->pport].child == ws) {
        S.s[d->parent].hp[d->pport].child = USBH_NONE8;
    }
    S.idmap[d->id] = USBH_NONE8;
    d->used = 0u;
    usbh_job_purge(ws);                                  /* G3-F7: no queued job outlives the slot it names */
    if (d->rule1 && reason == USBH_GONE_DETACH) {        /* ONLY rule 1's removal (A2.1; review attempt 2 C-1) */
        uint32_t pref = d->parent == USBH_NONE8 ? d->root : (USBH_PREF_HUB | (uint32_t)d->parent << 8 | d->pport);
        usbh_hport_t *h = usbh_hport(pref);
        if (d->rdstall && d->xfer == 0u) {
            usbh_drop_add((uint32_t)d->vid << 16 | d->pid);   /* the late drop (THE SESSION'S CHOICE (A2-vii)) */
        }
        if (h->conn && !h->deb && !h->queued && h->child == USBH_NONE8) {
            h->queued = 1u;                              /* the debounce's end is one-shot: the slot-free J_ENUM (6.10) */
            usbh_job_push(J_ENUM, USBH_NONE8, pref, 0u);
        }
    }
}

/* ---- the job engine ---------------------------------------------------------------------------------------------------- */
static void usbh_job_end(void)
{
    if (C.kind == J_ENUM) {
        usbh_hport(C.pref)->queued = 0u;
    }
    C.kind = J_NONE;
    S.o[0].kind = OP_NONE;
    S.token = 0u;
}

static void usbh_job_to_remove(uint32_t ws, uint32_t reason)
{
    if (C.kind == J_ENUM) {
        usbh_hport(C.pref)->queued = 0u;
    }
    C.kind = J_REMOVE;
    C.phase = RM_PICK;
    C.ws = (uint8_t)ws;
    C.reason = (uint8_t)reason;
    S.o[0].kind = OP_NONE;
}

/* abandon (spec 6.6): an err record; while the token is held the port is disabled FIRST (C2-5), then the token released */
void usbh_abandon(uint32_t step, uint32_t cc, uint32_t try_)
{
    uint32_t v;

    usbh_err_rec(C.ws, step, cc, try_, USBH_ACT_ABANDON);
    if (S.token) {
        if ((C.pref & USBH_PREF_HUB) == 0u) {
            usbh_portsc_write(C.pref, PS_PED);           /* a root port: PED written 1 (p.372), then read back */
            v = usbh_portsc(C.pref);
            if ((v & PS_PED) != 0u) {
                usbh_dead(USBH_WHY_PED);                 /* the token never released (C3-5) */
                return;
            }
        } else {
            C.phase = AB_DIS;                            /* a hub port: ClearPortFeature(PORT_ENABLE) (usb_hub.c) */
            C.try_ = 0u;
            C.ab_ws = (C.pref >> 8) & 0x7Fu;
            C.ab_up = 0u;
            C.rq_idx = (uint16_t)(C.pref & 0xFFu);
            usbh_ctl_begin(0u, C.ab_ws, RT_H2D_CLS_OTH, RQ_CLEAR_FEATURE, PF_ENABLE, C.pref & 0xFFu, 0u);
            return;
        }
    }
    usbh_enum_finish();
}

/* after an abandonment's disable (or with no token): the token released, the slot removed */
void usbh_enum_finish(void)
{
    S.token = 0u;
    if (C.ws != USBH_NONE8 && S.s[C.ws].used) {
        usbh_job_to_remove(C.ws, USBH_GONE_ABANDON);
    } else {
        usbh_job_end();
    }
}

/* a control result: 1 success; 0 the request was re-issued (its one retry); -1 a final failure (the caller decides) */
int usbh_ctl_result_retry(uint32_t step)
{
    usbh_op_t *o = &S.o[0];
    uint32_t cc = o->code;

    if (cc == CC_SUCCESS) {
        return 1;
    }
    if (cc != CC_STALL && C.try_ == 0u) {
        C.try_ = 1u;
        usbh_err_rec(C.ws, step, cc, 1u, USBH_ACT_RETRY);
        usbh_ctl_begin(0u, o->ws, C.rq_rt, C.rq_req, C.rq_val, C.rq_idx, C.rq_len);
        return 0;
    }
    return -1;
}

static void usbh_ctl_req(uint32_t ws, uint32_t step, uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen)
{
    C.step = (uint8_t)step;
    C.try_ = 0u;
    C.rq_rt = (uint8_t)bmrt;
    C.rq_req = (uint8_t)breq;
    C.rq_val = (uint16_t)wval;
    C.rq_idx = (uint16_t)widx;
    C.rq_len = (uint16_t)wlen;
    usbh_ctl_begin(0u, ws, bmrt, breq, wval, widx, wlen);
}

static uint32_t usbh_got_len(void)
{
    return S.o[0].wlen > S.o[0].dresid ? S.o[0].wlen - S.o[0].dresid : 0u;
}

static void usbh_cmd_simple(uint32_t type, uint64_t pa, uint32_t id, uint32_t dci, uint32_t extra)
{
    uint32_t t[4];

    usbh_trb_cmd(t, type, pa, id, dci, extra, 0u);
    usbh_op_cmd(0u, t);
}

/* E2's outcome, for a root port or (from usb_hub.c) a hub port: the class and the Slot Context Speed known; then E3 */
void usbh_enum_after_reset(uint32_t cls, uint32_t sctx)
{
    C.cls = (uint8_t)cls;
    C.sctx = (uint8_t)sctx;
    usbh_log(USBH_REC_PORT, USBH_NONE8, C.pref, C.wps, C.wpc, USBH_PEV_RESET | cls << 8, 0u, 0u);
    C.phase = EN_E3;
    usbh_op_timer(0u, USBH_TRSTRCY_MS);
}

static void usbh_enum_slot_fill(uint32_t ws)
{
    usbh_slot_t *d = slot(ws), *h;
    uint32_t pref = C.pref;

    d->cls = C.cls;
    d->sctx = C.sctx;
    d->mps0 = d->cls == USBH_SPD_HS ? 64u : 8u;
    if (pref & USBH_PREF_HUB) {
        uint32_t hw = (pref >> 8) & 0x7Fu, port = pref & 0xFFu;
        h = slot(hw);
        d->parent = (uint8_t)hw;
        d->pport = (uint8_t)port;
        d->root = h->root;
        d->depth = (uint8_t)(h->depth + 1u);
        d->route = usbh_route(h->route, h->depth, port);
        if (d->cls != USBH_SPD_HS) {                     /* D10.5 / footnote 108: the HS hub that isolates the LS/FS environment */
            if (h->cls == USBH_SPD_HS) {
                d->tt_id = h->id;
                d->tt_port = (uint8_t)port;
                d->tt_ws = (uint8_t)hw;
            } else {
                d->tt_id = h->tt_id;
                d->tt_port = h->tt_port;
                d->tt_ws = h->tt_ws;
            }
        }
        h->hp[port].child = (uint8_t)ws;
    } else {
        d->parent = USBH_NONE8;
        d->pport = (uint8_t)pref;
        d->root = (uint8_t)pref;
        d->depth = 0u;
        d->route = 0u;
        S.rp[pref].child = (uint8_t)ws;
    }
}

/* an interface just ended in the walk: if of alternate 0 and not armed, its ifx entry (A2.4 (1); logged at E16, non-hub devices only) */
static void usbh_walk_ifx(usbh_slot_t *d, const usbh_ifx_t *x, int valid, int armed)
{
    uint32_t k;
    volatile uint8_t *a;
    const volatile uint8_t *b;

    if (!valid || armed || d->nifx >= USBH_IFX) {
        return;
    }
    a = (volatile uint8_t *)&d->ifx[d->nifx];
    b = (const volatile uint8_t *)x;
    for (k = 0u; k < sizeof *x; k++) {
        a[k] = b[k];
    }
    d->nifx++;
}

/* E12: the configuration's walk (D8.3) - alternate 0 only; the first FOUR HID interfaces with an interrupt IN of at most 512 bytes
 * (A2.3; a fifth: note ifmax; above 512: not armed, note mpsmax); a hub's one IN; every alternate-0 interface not armed kept for ifx */
static int usbh_enum_walk(uint32_t ws, uint32_t len)
{
    usbh_slot_t *d = slot(ws);
    uint32_t off = 0u, bl, ty, cur_cls = 0u, alt = 0u, nhid = 0u, taken = 0u, cur_if = 0u, k, mps;
    int in_hid = 0, ep_done = 0, valid = 0, armed = 0;
    usbh_ifx_t x;

    for (k = 0u; k < USBH_PIPES; k++) {
        d->p[k].dci = 0u;
    }
    d->nifx = 0u;
    x.ifn = 0u; x.neps = 0u; x.ep = 0u; x.attr = 0u; x.bint = 0u; x.cls[0] = 0u; x.cls[1] = 0u; x.cls[2] = 0u; x.mps = 0u;
    d->cfgval = (uint8_t)usbh_buf8(ws, 5u);
    while (off + 2u <= len) {
        bl = usbh_buf8(ws, off);
        ty = usbh_buf8(ws, off + 1u);
        if (bl < 2u || off + bl > len) {
            return 0;
        }
        if (ty == DT_INTERFACE) {
            if (bl < 9u) {
                return 0;                                /* a short interface descriptor */
            }
            usbh_walk_ifx(d, &x, valid, armed);
            cur_if = usbh_buf8(ws, off + 2u);
            alt = usbh_buf8(ws, off + 3u);
            cur_cls = usbh_buf8(ws, off + 5u);
            if (cur_cls == HUB_CLASS) {
                d->is_hub = 1u;
            }
            valid = alt == 0u;
            armed = 0;
            x.ifn = (uint8_t)cur_if;
            x.neps = (uint8_t)usbh_buf8(ws, off + 4u);
            x.cls[0] = (uint8_t)cur_cls;
            x.cls[1] = (uint8_t)usbh_buf8(ws, off + 6u);
            x.cls[2] = (uint8_t)usbh_buf8(ws, off + 7u);
            x.ep = 0u; x.attr = 0u; x.bint = 0u; x.mps = 0u;
            in_hid = 0;
            ep_done = 0;
            if (alt == 0u && (cur_cls == HID_CLASS || (cur_cls == HUB_CLASS && taken == 0u))) {
                if (cur_cls == HID_CLASS) {
                    nhid++;
                }
                if (taken < USBH_PIPES && (cur_cls == HUB_CLASS || nhid <= USBH_PIPES)) {
                    in_hid = 1;
                    d->p[taken].ifn = (uint8_t)cur_if;
                    d->p[taken].cls[0] = (uint8_t)cur_cls;
                    d->p[taken].cls[1] = (uint8_t)usbh_buf8(ws, off + 6u);
                    d->p[taken].cls[2] = (uint8_t)usbh_buf8(ws, off + 7u);
                    d->p[taken].hid = cur_cls == HID_CLASS;
                    d->p[taken].rdlen = 0u;
                }
            }
        } else if (ty == DT_ENDPOINT) {
            if (bl < 7u) {
                return 0;
            }
            if (valid && x.ep == 0u) {                   /* the interface's first endpoint, for its ifx record */
                x.ep = (uint8_t)usbh_buf8(ws, off + 2u);
                x.attr = (uint8_t)usbh_buf8(ws, off + 3u);
                x.mps = (uint16_t)usbh_buf16(ws, off + 4u);
                x.bint = (uint8_t)usbh_buf8(ws, off + 6u);
            }
            if (in_hid && !ep_done && (usbh_buf8(ws, off + 2u) & EPA_IN) != 0u && EPATTR_TYPE(usbh_buf8(ws, off + 3u)) == EPATTR_INT) {
                usbh_pipe_t *p = &d->p[taken];
                mps = usbh_buf16(ws, off + 4u) & 0x7FFu;
                ep_done = 1;
                in_hid = 0;
                if (mps > USBH_BUF_AREA) {               /* above the 512-byte report area: not armed, logged (A2.3) */
                    usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_MPSMAX, mps, 0u, 0u, 0u, 0u);
                } else {
                    p->epaddr = (uint8_t)usbh_buf8(ws, off + 2u);
                    p->mps = (uint16_t)mps;
                    p->bint = (uint8_t)usbh_buf8(ws, off + 6u);
                    p->dci = (uint8_t)(2u * EPA_NUM(p->epaddr) + 1u);
                    taken++;
                    armed = 1;
                }
            }
        } else if (ty == DT_HID && bl >= 9u && in_hid && usbh_buf8(ws, off + 6u) == DT_HID_REPORT) {
            d->p[taken].rdlen = (uint16_t)usbh_buf16(ws, off + 7u);
        }
        off += bl;
    }
    usbh_walk_ifx(d, &x, valid, armed);
    if (nhid > USBH_PIPES) {
        usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_IFMAX, nhid, 0u, 0u, 0u, 0u);   /* replacing note if3 (A2.3) */
    }
    if (d->dclass[0] == HUB_CLASS) {
        d->is_hub = 1u;
    }
    return 1;
}

/* E13: Configure Endpoint for the armed interfaces (D11.1, D11.3); also the hub's (H3, with the hub fields) */
void usbh_cfg_ep(uint32_t ws, uint32_t hubf)
{
    usbh_slot_t *d = slot(ws);
    uint32_t k, add = ICC_A0, maxdci = 1u;

    usbh_ctx_clear_in(ws);
    for (k = 0u; k < USBH_PIPES; k++) {
        usbh_pipe_t *p = &d->p[k];
        if (p->dci == 0u) {
            continue;
        }
        p->n = 0u;
        p->cc = 0u;
        usbh_ring_init(&p->r, usbh_spg(ws, USBH_SPG_RA + k));
        p->ival = (uint8_t)usbh_ival(d->cls, p->bint, d->is_hub);
        ctx_ep(ws, p->dci, EP_TYPE_INT_IN, p->mps, p->ival, &p->r, p->mps);
        add |= 1u << p->dci;
        if (p->dci > maxdci) {
            maxdci = p->dci;
        }
    }
    usbh_ctx_icc(ws, add);
    usbh_ctx_slot(ws, maxdci, hubf);
    usbh_ctx_clean_in(ws);
    usbh_cmd_simple(T_CFGEP, usbh_pg_pa(usbh_spg(ws, USBH_SPG_IN)), d->id, 0u, 0u);
}

static int usbh_dropped(uint32_t vidpid)
{
    uint32_t i;

    for (i = 0u; i < S.ndrop; i++) {
        if (S.dropped[i] == vidpid) {
            return 1;
        }
    }
    return 0;
}

static void usbh_drop_add(uint32_t vidpid)
{
    if (!usbh_dropped(vidpid) && S.ndrop < USBH_DROPPED) {
        S.dropped[S.ndrop++] = vidpid;
    }
}

#ifdef AM_CORES_USB_PTR
/* MJ-7.2 (ADR-0090 A4.1): the named device (the Competition Pro, whose identity core 0 published in ptt from am_pad_quirk.h): true iff ptt carries its magic, the pad was not disabled at
 * init (a wrong maplen, MJ-4.5) and vidpid == vid << 16 | pid of the cell. No VID:PID literal is spelled in the worker's range (the identity has ONE source). The cell is read through S.cells. */
static int usbh_named(uint32_t vidpid)
{
    const usb_ptt_t *t = &S.cells->ptt;

    if (__atomic_load_n(&t->magic, __ATOMIC_ACQUIRE) != USB_PTT_MAGIC || S.ptr.pad_off) {
        return 0;
    }
    return vidpid == ((uint32_t)t->vid << 16 | (uint32_t)t->pid);
}

/* MJ-9.1: the report descriptor's bytes of a class 3/0/0 interface into the log, 16 bytes a record, at most 16 records (the first 256 bytes); `len` is the total */
static void usbh_rdesc_dump(uint32_t ws, uint32_t ifn, uint32_t len)
{
    uint32_t k, j, w[4], nrec = (len + 15u) / 16u;

    if (nrec > 16u) {
        nrec = 16u;
    }
    for (k = 0u; k < nrec; k++) {
        for (j = 0u; j < 4u; j++) {
            uint32_t b, v = 0u;
            for (b = 0u; b < 4u; b++) {
                uint32_t off = 16u * k + 4u * j + b;
                v |= (off < len ? usbh_buf8(ws, off) : 0u) << (8u * b);       /* little-endian: byte b of the word is (word >> 8b) & 0xFF */
            }
            w[j] = v;
        }
        usbh_log(USBH_REC_RDESC, ws, (ifn << 8) | k, len, w[0], w[1], w[2], w[3]);
    }
}
#endif

#ifdef AM_CORES_USB_PAD
/* R0576 (SPEC OP-6.2, OP-11.1, OP-11.2; ADR-0090 A5.4, A5.5): the selection of a class 3/0/0 interface of a non-named device, ONCE, bracketed by two reads of the counter HERE (the glue
 * calls no clock: A5.3 K1); this function is THE SOLE OWNER of the PADCLS record and of px_walk, px_drv, px_notjoy, px_struct, px_refused_other, px_full, px_coll, px_dt_max, px_prj (C-6) */
static void usbh_padcls(uint32_t ws, uint32_t ifi, uint32_t len)
{
    usbh_padres_t res;
    uint64_t t0 = usbh_hw_now(), dt;
    uint32_t v = usbh_ptr_pad_walk(ws, ifi, len, &res), extra = res.ncoll > 1u ? res.ncoll - 1u : 0u;

    dt = usbh_hw_now() - t0;
    S.ptr.px[PX_WALK]++;
    if (v == AM_HID_SEL_DRIVEN) {
        S.ptr.px[PX_DRV]++;
    } else if (v == AM_HID_SEL_NOTJOY) {
        S.ptr.px[PX_NOTJOY]++;
    } else if (v == AM_HID_SEL_STRUCT) {
        S.ptr.px[PX_STRUCT]++;
    } else if (v == AM_HID_SEL_POOLFULL) {
        S.ptr.px[PX_FULL]++;
    } else {
        S.ptr.px[PX_OTHER]++;                            /* long, malformed, pushdeep, extusage, fieldbig, multipkt, toorid */
    }
    S.ptr.px[PX_COLL] += extra;                          /* the joystick collections NOT driven: the sum of the records' extra (N4-1) */
    if ((uint32_t)dt > S.ptr.px[PX_DTMAX]) {
        S.ptr.px[PX_DTMAX] = (uint32_t)dt;
    }
    S.ptr.px[PX_PRJ] += res.prj;
    /* OP-11.1: a = if << 8 | verdict; b = page << 16 | usage (or none); c = rid | cand << 8 | extra << 16 | collection index (0) << 24; d = source length | projection length << 16;
     * e = dt (counter ticks, low 32 bits); f = fields | ncoll << 8 | mps << 16 */
    usbh_log(USBH_REC_PADCLS, ws, (uint32_t)S.s[ws].p[ifi].ifn << 8 | v, res.app, res.rid | res.ncand << 8 | extra << 16, res.slen | res.plen << 16, (uint32_t)dt,
             res.f | res.ncoll << 8 | res.mps << 16);
}
#endif

/* E15: the next armed HID interface's report descriptor, or E16 */
static void usbh_enum_e15_next(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);
    usbh_pipe_t *p;
    uint32_t len;

    while (C.ifi < USBH_PIPES) {
        p = &d->p[C.ifi];
        if (p->dci == 0u || !p->hid) {
            C.ifi++;
            continue;
        }
#ifdef AM_CORES_USB_PTR
        if (usbh_named((uint32_t)d->vid << 16 | d->pid)) {      /* MJ-7.2: never asked, at any enumeration; not added to the learned list (it needs no entry) */
            usbh_log(USBH_REC_HID, ws, p->ifn, USBH_HID_NAMED, 0u, 0u, 0u, 0u);
            S.ptr.pt[PD_NAMED]++;
            C.ifi++;
            continue;
        }
#endif
        if (usbh_dropped((uint32_t)d->vid << 16 | d->pid)) {
            usbh_log(USBH_REC_HID, ws, p->ifn, USBH_HID_SKIP, 0u, 0u, 0u, 0u);
            C.ifi++;
            continue;
        }
        len = p->rdlen < USBH_BUF_CTL_LEN ? p->rdlen : USBH_BUF_CTL_LEN;
        d->rd_t = usbh_hw_now();
        C.phase = EN_E15;
        usbh_ctl_req(ws, 15u, RT_D2H_STD_IF, RQ_GET_DESCRIPTOR, DT_HID_REPORT << 8, p->ifn, len);
        return;
    }
    C.phase = EN_E16;
}

#ifdef AM_CORES_USB_KBD
/* KB-7.1: the next keyboard interface (cls 3/1/1, a HID pipe) from the cursor C.bit gets E17 (SET_IDLE), then E18 (SET_PROTOCOL(boot)); 1 = E17 begun */
static int usbh_enum_kbd_next(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);

    while (C.bit < USBH_PIPES) {
        usbh_pipe_t *p = &d->p[C.bit];
        if (p->dci != 0u && p->hid && p->cls[0] == 3u && p->cls[1] == 1u && p->cls[2] == 1u && S.kb.enabled && !usbh_dropped((uint32_t)d->vid << 16 | d->pid)) {
            C.phase = EN_E17;
            usbh_ctl_req(ws, 17u, RT_H2D_CLS_IF, RQ_SET_IDLE, 0u, p->ifn, 0u);
            return 1;
        }
#ifdef AM_CORES_USB_PTR
        if (p->dci != 0u && p->hid && p->cls[0] == 3u && p->cls[1] == 1u && p->cls[2] == 2u && S.ptr.enabled && !usbh_dropped((uint32_t)d->vid << 16 | d->pid)) {
            C.phase = EN_E18;                                /* MJ-6.1: a boot mouse gets SET_PROTOCOL(boot) and no SET_IDLE (MJ-6.2) */
            usbh_ctl_req(ws, 18u, RT_H2D_CLS_IF, RQ_SET_PROTOCOL, 0u, p->ifn, 0u);
            return 1;
        }
#endif
        C.bit++;
    }
    return 0;
}
#endif

#ifdef AM_CORES_USB_PTR
/* MJ-7.4: at E16, before the pipes are armed: a HID pipe of class 3/0/0 of the named device is the pad pipe (pk = 2: driven when ptt.state is 1, refused when it is 2: the refusal is
 * usbh_ptr_mount's); every other class 3/0/0 interface is NOT driven: pk stays 0, pd_other++, the pipe is armed, counted and dropped as P3 ships it, and no frame is sent for it */
static void usbh_ptr_classify(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);
    uint32_t k, named = (uint32_t)usbh_named((uint32_t)d->vid << 16 | d->pid);

    for (k = 0u; k < USBH_PIPES; k++) {
        usbh_pipe_t *p = &d->p[k];
        if (p->dci == 0u || !p->hid || p->cls[0] != 3u || p->cls[1] != 0u || p->cls[2] != 0u) {
            continue;
        }
        if (named && S.ptr.enabled) {
            p->pk = 2u;
#ifdef AM_CORES_USB_PAD
        } else if (p->pm != 0u && S.ptr.enabled) {
            p->pk = 2u;                                  /* OP-7.1 (b): the selection DROVE it at E15 (MJ-7.4 amended) */
#endif
        } else {
            S.ptr.pt[PD_OTHER]++;
        }
    }
}
#endif

static void usbh_enum_e16(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);
    uint32_t k;

#ifdef AM_CORES_USB_KBD
    if (usbh_enum_kbd_next(ws)) {
        return;
    }
    for (k = 0u; k < USBH_PIPES; k++) {
        if (d->p[k].kbd) {
            usbh_kbd_mount(ws, k);                       /* KB-6.3: before the first arm, so STATUS attached is the first frame */
        }
    }
#endif
#ifdef AM_CORES_USB_PTR
    usbh_ptr_classify(ws);                               /* MJ-7.4: the pad pipe of the named device; every other 3/0/0 interface counted (pd_other) */
    for (k = 0u; k < USBH_PIPES; k++) {
        if (d->p[k].pk) {
            usbh_ptr_mount(ws, k);                       /* MJ-6.4, MJ-7.6: before the first arm, so the attach is the first frame of the stream */
        }
    }
#endif
    for (k = 0u; k < USBH_PIPES; k++) {
#ifdef AM_CORES_USB_KBD
        (void)usbh_kbd_arm_ok(ws, k);
#endif
#ifdef AM_CORES_USB_PTR
        (void)usbh_ptr_arm_ok(ws, k);
#endif
        usbh_pipe_arm(ws, k);
    }
    d->configured = 1u;
    d->counted = 1u;
    S.ndev++;
    usbh_dev_records(ws);
    usbh_job_end();
}

/* E15: rd=stall cc=6, the device kept, the next interface asked (its "rd=stall seen" bit, the late drop's input, A2.1) */
static void usbh_e15_stall_kept(uint32_t ws)
{
    usbh_slot_t *d = slot(ws);

    usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_STALL, CC_STALL, 0u, 0u, 0u);
    d->rdstall = 1u;
    C.ifi++;
    usbh_enum_e15_next(ws);
    if (C.phase == EN_E16) {
        usbh_enum_e16(ws);
    }
}

/* E15's wait reached its bound (1 s from the request) with no disconnect: for a STALL (rule 2), rd=stall cc=6 and the device kept; for a
 * timeout or a transaction error, revision 5's outcome, unchanged (the request failed twice: abandoned) */
void usbh_e15_wait_end(uint32_t ws)
{
    if (C.rdcc == CC_STALL) {
        S.o[0].kind = OP_NONE;
        usbh_e15_stall_kept(ws);
        return;
    }
    usbh_abandon(15u, CC_TRANSACTION, 2u);
}

static void usbh_in_enum_run(void)
{
    usbh_op_t *o = &S.o[0];
    uint32_t ws = C.ws, v, dw0, dw3, k, sum, len;
    usbh_slot_t *d = ws != USBH_NONE8 ? slot(ws) : NULL;
    int r;

    if (C.abort && C.phase != EN_E15 && C.phase != EN_E15W && C.phase < AB_DIS) {
        /* the port disconnected (spec 6.10; N9): the token released, the slot removed, the next port proceeds */
        S.token = 0u;
        if (ws != USBH_NONE8 && d->used) {
            usbh_job_to_remove(ws, USBH_GONE_DETACH);
        } else {
            usbh_job_end();
        }
        return;
    }
    switch (C.phase) {
    case EN_BEGIN:                                       /* E1a: the token BEFORE the reset (C-2) */
        S.token = 1u;
        C.ws = USBH_NONE8;
        if (C.pref & USBH_PREF_HUB) {
            C.phase = HR_SET;
            (void)usbh_hub_run();
            return;
        }
        C.phase = EN_RRESET;                             /* E2: PR = 1; a Port Status Change Event with PRC within 500 ms */
        o->kind = OP_RRESET;
        o->done = 0u;
        o->code = 0u;
        o->deadline = usbh_hw_now() + usbh_ms(USBH_RESET_MS);
        usbh_portsc_write(C.pref, PS_PR);
        return;
    case EN_RRESET:
        if (o->code == CC_TIMEOUT) {
            usbh_abandon(2u, 0u, 1u);
            return;
        }
        v = o->val;
        C.wps = (uint16_t)v;
        C.wpc = (uint16_t)(v >> 16);
        if ((usbh_portsc(C.pref) & PS_PED) == 0u) {
            usbh_abandon(2u, 0u, 1u);
            return;
        }
        k = PS_SPEED(v);
        if (S.psic != 0u) {
            if (k != S.spd_hs) {                         /* A1.3.4: the root-port speed must be W5's HS PSIV */
                usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_SPEED, k, 0u, 0u, 0u, 0u);
                usbh_abandon(2u, 0u, 1u);
                return;
            }
            usbh_enum_after_reset(USBH_SPD_HS, k);
            return;
        }
        if (k == SPD_ID_FS) {
            usbh_enum_after_reset(USBH_SPD_FS, k);
        } else if (k == SPD_ID_LS) {
            usbh_enum_after_reset(USBH_SPD_LS, k);
        } else if (k == SPD_ID_HS) {
            usbh_enum_after_reset(USBH_SPD_HS, k);
        } else {
            usbh_abandon(2u, 0u, 1u);
        }
        return;
    case EN_E3:                                          /* E4: Enable Slot */
        C.phase = EN_E4;
        usbh_cmd_simple(T_ENSLOT, 0u, 0u, S.stype, 0u);
        return;
    case EN_E4:
    case EN_E6E:
        if (o->code != CC_SUCCESS || (C.ws = (uint8_t)usbh_ws_alloc(o->slot_ret)) == USBH_NONE8) {
            C.ws = USBH_NONE8;
            usbh_abandon(4u, o->code, 1u);
            return;
        }
        ws = C.ws;
        usbh_enum_slot_fill(ws);
        usbh_enum_e5(ws);
        C.phase = EN_E6;
        usbh_cmd_simple(T_ADDRDEV, usbh_pg_pa(usbh_spg(ws, USBH_SPG_IN)), slot(ws)->id, 0u, 0u);   /* BSR 0 */
        return;
    case EN_E6:
        if (o->code == CC_SUCCESS) {
            C.phase = EN_E7;
            usbh_op_timer(0u, USBH_SETADDR_MS);
            return;
        }
        if (C.ntries == 0u) {                            /* Disable Slot, Enable Slot, E5 again, one retry (p.102) */
            C.ntries = 1u;
            usbh_err_rec(ws, 6u, o->code, 1u, USBH_ACT_RETRY);
            C.phase = EN_E6D;
            usbh_cmd_simple(T_DISSLOT, 0u, d->id, 0u, 0u);
            return;
        }
        usbh_abandon(6u, o->code, 2u);                   /* err step=E6 try=2 act=abandon, then gone reason=abandon */
        return;
    case EN_E6D:
        usbh_pg(USBH_PG_DCBAA)[2u * d->id] = 0u;
        usbh_pg(USBH_PG_DCBAA)[2u * d->id + 1u] = 0u;
        usbh_hw_clean(usbh_pg(USBH_PG_DCBAA) + 2u * d->id, 8u);
        S.idmap[d->id] = USBH_NONE8;
        d->used = 0u;
        if (d->parent == USBH_NONE8) {
            S.rp[d->root].child = USBH_NONE8;
        } else {
            S.s[d->parent].hp[d->pport].child = USBH_NONE8;
        }
        C.ws = USBH_NONE8;
        C.phase = EN_E6E;
        usbh_cmd_simple(T_ENSLOT, 0u, 0u, S.stype, 0u);
        return;
    case EN_E7:                                          /* E7: Addressed with a non-zero address, else abandoned [H26] */
        usbh_slot_ctx_out(ws, &dw0, &dw3);
        if (SC_STATE(dw3) != SC_ST_ADDRESSED || SC_ADDR(dw3) == 0u) {
            usbh_abandon(7u, 0u, 1u);
            return;
        }
        d->addr = (uint8_t)SC_ADDR(dw3);
        usbh_log(USBH_REC_ADDR, ws, d->addr, d->sctx | (uint32_t)d->cls << 4,
                 d->parent == USBH_NONE8 ? d->root : (USBH_PREF_HUB | (uint32_t)d->parent << 8 | d->pport), 0u, 0u, 0u);
        S.token = 0u;                                    /* E8 */
        C.phase = EN_E9;
        usbh_ctl_req(ws, 9u, RT_D2H_STD_DEV, RQ_GET_DESCRIPTOR, DT_DEVICE << 8, 0u, 8u);
        return;
    case EN_E9:
        r = usbh_ctl_result_retry(9u);
        if (r == 0) {
            return;
        }
        if (r < 0) {
            usbh_abandon(9u, o->code, 2u);
            return;
        }
        v = usbh_buf8(ws, 7u);
        if (v != 8u && v != 16u && v != 32u && v != 64u) {
            usbh_abandon(9u, 0u, 1u);
            return;
        }
        if (d->cls == USBH_SPD_FS && v != 8u) {          /* Evaluate Context: A0 = 0, A1 = 1 */
            d->mps0 = (uint8_t)v;
            usbh_ctx_clear_in(ws);
            usbh_ctx_icc(ws, ICC_A1);
            usbh_ctx_slot(ws, 1u, 0u);
            ctx_ep(ws, 1u, EP_TYPE_CTRL, v, 0u, &d->ep0, 8u);
            usbh_ctx_clean_in(ws);
            C.phase = EN_E9E;
            usbh_cmd_simple(T_EVALCTX, usbh_pg_pa(usbh_spg(ws, USBH_SPG_IN)), d->id, 0u, 0u);
            return;
        }
        d->mps0 = (uint8_t)v;
        C.phase = EN_E10;
        usbh_ctl_req(ws, 10u, RT_D2H_STD_DEV, RQ_GET_DESCRIPTOR, DT_DEVICE << 8, 0u, 18u);
        return;
    case EN_E9E:
        if (o->code != CC_SUCCESS) {
            usbh_abandon(9u, o->code, 1u);
            return;
        }
        C.phase = EN_E10;
        usbh_ctl_req(ws, 10u, RT_D2H_STD_DEV, RQ_GET_DESCRIPTOR, DT_DEVICE << 8, 0u, 18u);
        return;
    case EN_E10:
        r = usbh_ctl_result_retry(10u);
        if (r == 0) {
            return;
        }
        if (r < 0 || usbh_got_len() < 18u || usbh_buf8(ws, 0u) != 18u || usbh_buf8(ws, 1u) != DT_DEVICE) {
            usbh_abandon(10u, o->code, r < 0 ? 2u : 1u);
            return;
        }
        d->bcd = (uint16_t)usbh_buf16(ws, 2u);
        d->dclass[0] = (uint8_t)usbh_buf8(ws, 4u);
        d->dclass[1] = (uint8_t)usbh_buf8(ws, 5u);
        d->dclass[2] = (uint8_t)usbh_buf8(ws, 6u);
        d->vid = (uint16_t)usbh_buf16(ws, 8u);
        d->pid = (uint16_t)usbh_buf16(ws, 10u);
        if (d->dclass[0] == HUB_CLASS) {
            d->is_hub = 1u;
        }
        C.phase = EN_E11A;
        usbh_ctl_req(ws, 11u, RT_D2H_STD_DEV, RQ_GET_DESCRIPTOR, DT_CONFIG << 8, 0u, 9u);
        return;
    case EN_E11A:
        r = usbh_ctl_result_retry(11u);
        if (r == 0) {
            return;
        }
        if (r < 0 || usbh_got_len() < 9u) {
            usbh_abandon(11u, o->code, r < 0 ? 2u : 1u);
            return;
        }
        len = usbh_buf16(ws, 2u);
        if (len > USBH_BUF_CTL_LEN) {
            usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_CFGLONG, len, 0u, 0u, 0u, 0u);
        }
        if (len < 9u || len > USBH_BUF_CTL_LEN) {
            usbh_abandon(11u, 0u, 1u);
            return;
        }
        d->cfglen = (uint16_t)len;
        C.phase = EN_E11B;
        usbh_ctl_req(ws, 11u, RT_D2H_STD_DEV, RQ_GET_DESCRIPTOR, DT_CONFIG << 8, 0u, len);
        return;
    case EN_E11B:
        r = usbh_ctl_result_retry(11u);
        if (r == 0) {
            return;
        }
        if (r < 0 || usbh_got_len() < d->cfglen || !usbh_enum_walk(ws, d->cfglen)) {
            usbh_abandon(12u, o->code, r < 0 ? 2u : 1u);
            return;
        }
        if (d->is_hub) {                                 /* E13: a hub - H1 */
            C.phase = HB_H1;
            (void)usbh_hub_run();
            return;
        }
        for (k = 0u, v = 0u; k < USBH_PIPES; k++) {
            v += d->p[k].dci != 0u;
        }
        if (v == 0u) {
            C.phase = EN_E14;
            usbh_ctl_req(ws, 14u, RT_H2D_STD_DEV, RQ_SET_CONFIGURATION, d->cfgval, 0u, 0u);
            return;
        }
        C.phase = EN_E13;
        usbh_cfg_ep(ws, 0u);
        return;
    case EN_E13:
        d->hce_cc = o->code;
        if (o->code != CC_SUCCESS) {                     /* no SET_CONFIGURATION, abandoned */
            usbh_abandon(13u, o->code, 1u);
            return;
        }
        C.phase = EN_E14;
        usbh_ctl_req(ws, 14u, RT_H2D_STD_DEV, RQ_SET_CONFIGURATION, d->cfgval, 0u, 0u);
        return;
    case EN_E14:
        r = usbh_ctl_result_retry(14u);
        if (r == 0) {
            return;
        }
        if (r < 0) {
            usbh_abandon(14u, o->code, 2u);
            return;
        }
        C.ifi = 0u;
        usbh_enum_e15_next(ws);
        if (C.phase == EN_E16) {
            usbh_enum_e16(ws);
        }
        return;
    case EN_E15:
        if (!C.abort && o->code != CC_STALL) {
            r = usbh_ctl_result_retry(15u);
            if (r == 0) {
                return;
            }
        }
        if (C.abort) {
            usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_DROPPED, o->code, 0u, 0u, 0u);
            usbh_drop_add((uint32_t)d->vid << 16 | d->pid);
            usbh_job_to_remove(ws, USBH_GONE_DETACH);
            return;
        }
        if (o->code == CC_STALL && d->tt_id == 0u) {
            /* a STALL from a device NOT behind a TT: the device's answer to a request it does not support (USB 2.0 §9.4, PDF p.280;
             * the Request Error, §9.2.7, PDF p.275): rd=stall at once, the device kept */
            usbh_e15_stall_kept(ws);
            return;
        }
        if (o->code != CC_SUCCESS) {
            /* the Competition Pro's case (U7): it drops off the bus at the request - wait up to 1 s from it for the disconnect. RULE 2
             * (A2.1): behind a TT (the Slot Context's Parent Hub Slot ID != 0) a STALL takes this wait too, three transaction errors
             * through a TT being reflected "as a stall status result" (USB 2.0 §11.17.1, PDF p.392) */
            C.rdcc = o->code;
            C.phase = EN_E15W;
            if (C.pref & USBH_PREF_HUB) {
                (void)usbh_hub_run();
            } else {
                o->kind = OP_TIMER;
                o->done = 0u;
                o->deadline = d->rd_t + usbh_ms(USBH_DROP_MS);
            }
            return;
        }
        len = usbh_got_len();
        usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)), len != 0u ? len : 1u);
        for (k = 0u, sum = 0u; k < len; k++) {
            sum += usbh_buf8(ws, k);
        }
        usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_LEN, len, sum, 0u, 0u);
#ifdef AM_CORES_USB_PTR
        if (d->p[C.ifi].cls[0] == 3u && d->p[C.ifi].cls[1] == 0u && d->p[C.ifi].cls[2] == 0u) {
            usbh_rdesc_dump(ws, d->p[C.ifi].ifn, len);       /* MJ-9.1: after the HID LEN record, for every other class 3/0/0 interface whose request completed */
#ifdef AM_CORES_USB_PAD
            usbh_padcls(ws, C.ifi, len);                     /* R0576 OP-6.2: AFTER the dump (the log has the bytes whatever follows), before C.ifi++ */
#endif
        }
#endif
        C.ifi++;
        usbh_enum_e15_next(ws);
        if (C.phase == EN_E16) {
            usbh_enum_e16(ws);
        }
        return;
#ifdef AM_CORES_USB_KBD
    case EN_E17:                                         /* KB-7.5: a failure of SET_IDLE never costs the keyboard */
        if (o->code == CC_SUCCESS) {
            S.kb.kb[KB_IDLE_OK]++;
        } else if (o->code == CC_STALL) {
            S.kb.kb[KB_IDLE_STALL]++;                    /* tolerated: logged, not retried */
        } else {
            r = usbh_ctl_result_retry(17u);
            if (r == 0) {
                return;
            }
            S.kb.kb[KB_IDLE_FAIL]++;
        }
        C.phase = EN_E18;
        usbh_ctl_req(ws, 18u, RT_H2D_CLS_IF, RQ_SET_PROTOCOL, 0u, d->p[C.bit].ifn, 0u);
        return;
    case EN_E18:
#ifdef AM_CORES_USB_PTR
        if (d->p[C.bit].cls[2] == 2u) {                  /* MJ-6.3: a mouse; KB-7.5's rule word for word with the mouse's names */
            if (o->code == CC_STALL) {                   /* before usbh_ctl_result_retry, which abandons a STALL: NOT retried */
                S.ptr.pt[PT_PROT_STALL]++;
                S.ptr.pt[PT_SKIP]++;
                usbh_log(USBH_REC_HID, ws, d->p[C.bit].ifn, USBH_HID_SKIP, 0u, 0u, 0u, 0u);
                usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_PTRPROTO, d->p[C.bit].ifn, 0u, 0u, 0u, 0u);
            } else {
                r = usbh_ctl_result_retry(18u);
                if (r == 0) {
                    return;
                }
                if (r < 0) {
                    S.ptr.pt[PT_PROT_FAIL]++;
                    usbh_abandon(18u, o->code, 2u);
                    return;
                }
                S.ptr.pt[PT_PROT_OK]++;
                d->p[C.bit].pk = 1u;
            }
            C.bit++;
            C.phase = EN_E16;
            usbh_enum_e16(ws);
            return;
        }
#endif
        if (o->code == CC_STALL) {                       /* before usbh_ctl_result_retry, which abandons a STALL (KB-7.5) */
            S.kb.kb[KB_PROT_STALL]++;
            S.kb.kb[KB_SKIP]++;
            usbh_log(USBH_REC_HID, ws, d->p[C.bit].ifn, USBH_HID_SKIP, 0u, 0u, 0u, 0u);
            usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_KBDPROTO, d->p[C.bit].ifn, 0u, 0u, 0u, 0u);
        } else {
            r = usbh_ctl_result_retry(18u);
            if (r == 0) {
                return;
            }
            if (r < 0) {
                S.kb.kb[KB_PROT_FAIL]++;
                usbh_abandon(18u, o->code, 2u);
                return;
            }
            S.kb.kb[KB_PROT_OK]++;
            d->p[C.bit].kbd = 1u;
        }
        C.bit++;
        C.phase = EN_E16;
        usbh_enum_e16(ws);
        return;
#endif
    case EN_E15W:
        if (C.abort) {
            usbh_log(USBH_REC_HID, ws, d->p[C.ifi].ifn, USBH_HID_DROPPED, C.rdcc, 0u, 0u, 0u);
            usbh_drop_add((uint32_t)d->vid << 16 | d->pid);
            usbh_job_to_remove(ws, USBH_GONE_DETACH);
            return;
        }
        if (C.pref & USBH_PREF_HUB) {
            (void)usbh_hub_run();
            return;
        }
        usbh_e15_wait_end(ws);                           /* no disconnect within 1 s */
        return;
    default:
        (void)usbh_hub_run();
        return;
    }
}

/* ---- J_REMOVE (spec 6.10): children first, deepest first; each armed endpoint stopped; Disable Slot; freed ---------------- */
static uint32_t usbh_rm_target(uint32_t top)
{
    uint32_t t = top, i, found;

    for (;;) {
        found = USBH_NONE8;
        for (i = 0u; i < USBH_SLOTS; i++) {
            if (S.s[i].used && S.s[i].parent == t) {
                found = i;
                break;
            }
        }
        if (found == USBH_NONE8) {
            return t;
        }
        t = found;
    }
}

static void usbh_remove_run(void)
{
    usbh_op_t *o = &S.o[0];
    uint32_t t, k;
    usbh_slot_t *d;

    if (!S.s[C.ws].used) {
        usbh_job_end();
        return;
    }
    t = usbh_rm_target(C.ws);
    d = slot(t);
    d->removing = 1u;
    if (C.phase == RM_PICK || C.phase == RM_STOP) {
        if (C.phase == RM_STOP && o->kind == OP_CMD && o->done) {
            d->p[C.pipe].armed = 0u;
        }
        for (k = 0u; k < USBH_PIPES; k++) {
            if (d->p[k].dci != 0u && d->p[k].armed) {
                C.phase = RM_STOP;
                C.pipe = (uint8_t)k;
                usbh_cmd_simple(T_STOPEP, 0u, d->id, d->p[k].dci, 0u);   /* code 1 or 19 accepted */
                return;
            }
        }
        C.phase = RM_DIS;
        usbh_cmd_simple(T_DISSLOT, 0u, d->id, 0u, 0u);
        return;
    }
    usbh_ws_free(t, t == C.ws ? C.reason : USBH_GONE_PARENT);
    if (t == C.ws) {
        usbh_job_end();
        return;
    }
    C.phase = RM_PICK;
}

/* ---- J_EPRESET (spec 6.11): an interrupt IN's pipe reset, whatever the code (C-1) ---------------------------------------- */
static void usbh_epreset_run(void)
{
    uint32_t ws = C.ws, i, n;
    usbh_slot_t *d = slot(ws);
    usbh_pipe_t *p;
    uint64_t now = usbh_hw_now();

    if (C.pref >= USBH_PIPES) {                          /* R-USB-EPRESET-IDX (N-4): a job names a pipe 0..USBH_PIPES-1; no other index is ever pushed */
        usbh_job_end();
        return;
    }
    p = &d->p[C.pref];
    if (!d->used || d->removing || p->dci == 0u) {
        usbh_job_end();
        return;
    }
    switch (C.phase) {
    case EP_BEGIN:
        for (i = 0u, n = 0u; i < USBH_RESET_MAX; i++) {
            n += p->reset_t[i] != 0u && now - p->reset_t[i] < usbh_ms(USBH_RESET_WIN_MS);
        }
        if (n >= USBH_RESET_MAX) {                       /* more than 3 resets of one endpoint in 10 s: disarmed */
            p->disarmed = 1u;
#ifdef AM_CORES_USB_KBD
            if (p->kbd) {
                usbh_kbd_unmount(ws, C.pref);       /* KB-9.3: the keyboard is, from then on, functionally gone */
                p->kbd = 0u;
                p->held = 0u;
            }
#endif
#ifdef AM_CORES_USB_PTR
            if (p->pk) {
                usbh_ptr_unmount(ws, C.pref);       /* MJ-6.9: a mouse or pad pipe disarmed while the device stays enumerated is unmounted the same way */
                p->pk = 0u;
                p->held = 0u;
            }
#endif
            usbh_err_rec(ws, USBH_STEP_X, C.aux, 1u, USBH_ACT_DISARM);
            usbh_job_end();
            return;
        }
        p->reset_t[p->nreset % USBH_RESET_MAX] = now;
        p->nreset++;
        usbh_err_rec(ws, USBH_STEP_X, C.aux, 1u, USBH_ACT_RESET);
        C.phase = EP_RESET;
        usbh_cmd_simple(T_RESETEP, 0u, d->id, p->dci, 0u);    /* TSP 0 */
        return;
    case EP_RESET:                                       /* ClearFeature(ENDPOINT_HALT) to the device: its toggle (C-1) */
        C.phase = EP_CF;
        usbh_ctl_req(ws, USBH_STEP_X, RT_H2D_STD_EP, RQ_CLEAR_FEATURE, FS_ENDPOINT_HALT, p->epaddr, 0u);
        return;
    case EP_CF:
        C.phase = EP_DQ;
        usbh_cmd_simple(T_SETTRDQ, usbh_ring_enq_pa(&p->r) | p->r.cyc, d->id, p->dci, 0u);
        return;
    default:
        usbh_job_end();
#ifdef AM_CORES_USB_KBD
        (void)usbh_kbd_arm_ok(ws, C.pref);
#endif
#ifdef AM_CORES_USB_PTR
        (void)usbh_ptr_arm_ok(ws, C.pref);
#endif
        usbh_pipe_arm(ws, C.pref);
        return;
    }
}

#ifdef AM_CORES_USB_KBD
/* ---- J_KBDLED (KB-8.2, KB-8.3, KB-8.5): SET_REPORT(Output) with the Caps Lock byte, read when the job starts; one request, never retried --------------- */
static void usbh_kbdled_run(void)
{
    usbh_op_t *o = &S.o[0];
    uint32_t ws = C.ws, pi = C.pref & 3u, code;
    usbh_slot_t *d = slot(ws);
    usbh_pipe_t *p = &d->p[pi];
    uint8_t byte;

    if (!d->used || d->removing || !p->kbd) {
        usbh_job_end();
        return;
    }
    if (C.phase == 0u) {
        byte = (uint8_t)usbh_kbd_led_byte();
        C.phase = 1u;
        C.aux = byte;
        S.kb.kb[KB_LED_LAST] = byte;
        S.kb.kb[KB_LED_SENT]++;
        usbh_ctl_begin_out(0u, ws, RT_H2D_CLS_IF, RQ_SET_REPORT, 0x0200u, p->ifn, &byte, 1u);
        return;
    }
    code = o->code;
    if (code == CC_SUCCESS) {
        S.kb.kb[KB_LED_OK]++;
    } else {
        S.kb.kb[code == CC_STALL ? KB_LED_STALL : KB_LED_FAIL]++;
        usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_LED, code, C.aux, p->ifn, 0u, 0u);
    }
    usbh_job_end();
}
#endif

/* ---- the agent ---------------------------------------------------------------------------------------------------------- */
void usbh_enum_run(void)
{
    uint32_t guard;
    usbh_job_t *j;
    volatile uint8_t *a, *b;
    uint32_t i;

    for (guard = 0u; guard < 16u && S.phase == USB_ST_RUN; guard++) {
        if (C.kind == J_NONE) {
            if (S.qn == 0u) {
                return;
            }
            j = &S.q[S.qh];
            a = (volatile uint8_t *)&C;
            b = (volatile uint8_t *)j;
            for (i = 0u; i < sizeof C; i++) {
                a[i] = b[i];
            }
            S.qh = (S.qh + 1u) % USBH_JOBS;
            S.qn--;
            S.o[0].kind = OP_NONE;
            S.o[0].done = 0u;
            if (C.kind == J_ENUM) {
                C.ws = USBH_NONE8;
                C.phase = EN_BEGIN;
            }
        } else if (S.o[0].kind != OP_NONE && !S.o[0].done) {
            return;                                      /* the job waits on its one operation */
        }
        if (C.kind == J_ENUM) {
            usbh_in_enum_run();
        } else if (C.kind == J_REMOVE) {
            usbh_remove_run();
        } else if (C.kind == J_EPRESET) {
            usbh_epreset_run();
        } else if (C.kind == J_HUBCHG) {
            (void)usbh_hub_run();
#ifdef AM_CORES_USB_KBD
        } else if (C.kind == J_KBDLED) {
            usbh_kbdled_run();
#endif
        } else {
            C.kind = J_NONE;
        }
    }
}
