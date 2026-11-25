/*
 * usb_hub.c - R0568 (ADR-0090 D9, D12; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment A1 RATIFIED 2026-11-24;
 * Amendment A2 RATIFIED 2026-11-25; spec revision 6, 6.7 with H9r): chapter 11 - the hub's configuration (H1-H6, in the order SET_CONFIGURATION, GetHubDescriptor, the first
 * Configure Endpoint: D9.3), its status-change endpoint (H7), the hub-port reset (H8), connection and over-current (H9-H11), the
 * abandonment's hub-port disable and its escalation (spec 6.6, C3-5), H14's retry. Model in force: Opus 5.5. Built only with
 * AMINDS_USB_HOST (spec 2). The rule set U1-U12 (ADR-0090 D4) binds this unit: see usb_host.h.
 */
#include <stdint.h>
#include <stddef.h>
#include "usb_host.h"
#include "usb_host_hw.h"
#include "usb_cells.h"

#define S usbh_state
#define C (usbh_state.cur)

static uint32_t usbh_hub_ws(void) { return (C.pref >> 8) & 0x7Fu; }
static uint32_t usbh_hub_port(void) { return C.pref & 0xFFu; }

static void usbh_hreq(uint32_t ws, uint32_t step, uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen)
{
    C.step = (uint8_t)step;
    C.rq_rt = (uint8_t)bmrt;
    C.rq_req = (uint8_t)breq;
    C.rq_val = (uint16_t)wval;
    C.rq_idx = (uint16_t)widx;
    C.rq_len = (uint16_t)wlen;
    usbh_ctl_begin(0u, ws, bmrt, breq, wval, widx, wlen);
}

/* H14: a hub request that fails (a STALL included) is retried once; 1 success, 0 retried, -1 the hub is to be abandoned */
static int usbh_hub_result(void)
{
    usbh_op_t *o = &S.o[0];

    if (o->code == CC_SUCCESS) {
        C.try_ = 0u;
        return 1;
    }
    if (C.try_ == 0u) {
        C.try_ = 1u;
        S.errors++;
        usbh_log(USBH_REC_ERR, o->ws, USBH_STEP_H | C.step, o->code, 1u, USBH_ACT_RETRY, 0u, 0u);
        usbh_ctl_begin(0u, o->ws, C.rq_rt, C.rq_req, C.rq_val, C.rq_idx, C.rq_len);
        return 0;
    }
    C.try_ = 0u;
    return -1;
}

static void usbh_hub_abandon_tree(uint32_t ws, uint32_t step, uint32_t cc)
{
    S.errors++;
    usbh_log(USBH_REC_ERR, ws, USBH_STEP_H | step, cc, 2u, USBH_ACT_ABANDON, 0u, 0u);
    if (C.kind == J_ENUM) {
        usbh_hport(C.pref)->queued = 0u;
    }
    S.token = 0u;
    C.kind = J_REMOVE;
    C.phase = RM_PICK;
    C.ws = (uint8_t)ws;
    C.reason = USBH_GONE_ABANDON;
    S.o[0].kind = OP_NONE;
}

static void usbh_hub_wait_bit(uint32_t hw, uint32_t port, uint64_t deadline)
{
    usbh_op_t *o = &S.o[0];

    usbh_pipe_arm(hw, 0u);                                /* the status endpoint armed (H6), so the change can arrive */
    o->kind = OP_HUBBIT;
    o->ws = (uint8_t)hw;
    o->port = (uint8_t)port;
    o->done = 0u;
    o->code = 0u;
    o->deadline = deadline;
    if ((S.s[hw].pend & (1u << port)) != 0u) {
        o->done = 1u;                                     /* already reported */
        o->code = CC_SUCCESS;
    }
}

/* after a job took its own bit: the rest is J_HUBCHG's; with nothing left the status endpoint is re-armed */
static void usbh_hub_rest(uint32_t hw)
{
    if (S.s[hw].pend != 0u) {
        if (!usbh_job_queued(J_HUBCHG, hw, 0u)) {
            usbh_job_push(J_HUBCHG, hw, 0u, 0u);
        }
    } else {
        usbh_pipe_arm(hw, 0u);
    }
}

/* the status-change endpoint's completion (H7): the bitmap kept; the waiting job's bit resolves it; else J_HUBCHG */
void usbh_hub_int(uint32_t ws, uint32_t bitmap)
{
    usbh_op_t *o = &S.o[0];

    S.s[ws].pend |= (uint16_t)bitmap;
    if (o->kind == OP_HUBBIT && !o->done && o->ws == ws) {
        if ((bitmap & (1u << o->port)) != 0u) {
            o->done = 1u;
            o->code = CC_SUCCESS;
        } else {
            usbh_pipe_arm(ws, 0u);
        }
        return;
    }
    if (C.kind == J_HUBCHG && C.ws == ws) {
        return;                                          /* the running J_HUBCHG takes the new bits */
    }
    if (!usbh_job_queued(J_HUBCHG, ws, 0u)) {
        usbh_job_push(J_HUBCHG, ws, 0u, 0u);
    }
}

/* the hub ports' debounce (E1 for H9) */
void usbh_hub_timers(void)
{
    uint32_t w, p;
    uint64_t now = usbh_hw_now();
    usbh_hport_t *h;

    for (w = 0u; w < USBH_SLOTS; w++) {
        if (!S.s[w].used || !S.s[w].is_hub || !S.s[w].configured) {
            continue;
        }
        for (p = 1u; p <= S.s[w].nports && p <= USBH_HPORTS; p++) {
            h = &S.s[w].hp[p];
            if (h->deb && now >= h->deb_end) {
                h->deb = 0u;
                if (h->conn && !h->queued && h->child == USBH_NONE8) {
                    h->queued = 1u;
                    usbh_job_push(J_ENUM, USBH_NONE8, USBH_PREF_HUB | w << 8 | p, 0u);
                }
            }
        }
    }
}

static uint32_t usbh_stat_wps(uint32_t hw)
{
    return usbh_buf8(hw, 0u) | usbh_buf8(hw, 1u) << 8;
}

static uint32_t usbh_stat_wpc(uint32_t hw)
{
    return (usbh_buf8(hw, 2u) | usbh_buf8(hw, 3u) << 8) & WPC_MASK;   /* bit 5 masked (H7) */
}

static uint32_t usbh_lowbit(uint32_t v)
{
    uint32_t i;

    for (i = 0u; i < 16u; i++) {
        if ((v & (1u << i)) != 0u) {
            return i;
        }
    }
    return 16u;
}

/* J_HUBCHG (H7, H9-H11) */
static int usbh_hubchg_run(void)
{
    uint32_t hw = C.ws, b, k, r;
    usbh_slot_t *h = &S.s[hw];

    if (!h->used || h->removing || h->cfg_failed) {
        C.kind = J_NONE;
        return 1;
    }
    switch (C.phase) {
    case HC_NEXT:
        b = usbh_lowbit(h->pend);
        if (b == 16u) {
            C.kind = J_NONE;
            usbh_pipe_arm(hw, 0u);                       /* ring A re-armed after the clears (H7) */
            return 1;
        }
        C.bit = (uint8_t)b;
        C.try_ = 0u;
        C.phase = HC_GS;
        if (b == 0u) {
            usbh_hreq(hw, 7u, RT_D2H_CLS_DEV, RQ_GET_STATUS, 0u, 0u, 4u);           /* GetHubStatus */
        } else {
            usbh_hreq(hw, 7u, RT_D2H_CLS_OTH, RQ_GET_STATUS, 0u, b, 4u);            /* GetPortStatus(n) */
        }
        return 1;
    case HC_GS:
        r = (uint32_t)usbh_hub_result();
        if ((int)r == 0) {
            return 1;
        }
        if ((int)r < 0) {
            usbh_hub_abandon_tree(hw, 7u, S.o[0].code);
            return 1;
        }
        C.wps = (uint16_t)usbh_stat_wps(hw);
        C.wpc = (uint16_t)usbh_stat_wpc(hw);
        if (C.bit == 0u) {
            C.wpc &= (uint16_t)3u;                       /* C_HUB_LOCAL_POWER, C_HUB_OVER_CURRENT */
        }
        C.aux = C.wpc;                                   /* the change as read, acted on after the clears */
        C.phase = HC_CLR;
        S.o[0].kind = OP_NONE;
        /* fall through: clear each set C_ bit */
        /* FALLTHROUGH */
    case HC_CLR:
        if (C.phase == HC_CLR && S.o[0].kind == OP_XFER && S.o[0].done) {
            r = (uint32_t)usbh_hub_result();
            if ((int)r == 0) {
                return 1;
            }
            if ((int)r < 0) {
                usbh_hub_abandon_tree(hw, 7u, S.o[0].code);
                return 1;
            }
            C.wpc &= (uint16_t)~(1u << C.hcf);
            S.o[0].kind = OP_NONE;
        }
        k = usbh_lowbit(C.wpc & (C.bit == 0u ? 3u : WPC_MASK));
        if (k != 16u && (C.wpc & (1u << k)) != 0u) {
            C.hcf = (uint8_t)k;
            if (C.bit == 0u) {
                usbh_hreq(hw, 7u, RT_H2D_CLS_DEV, RQ_CLEAR_FEATURE, HF_C_LOCAL_POWER + k, 0u, 0u);
            } else {
                usbh_hreq(hw, 7u, RT_H2D_CLS_OTH, RQ_CLEAR_FEATURE, PF_C_CONNECTION + k, C.bit, 0u);
            }
            return 1;
        }
        /* act on the change read before the clears (H9-H11) */
        if (C.bit != 0u && C.bit <= h->nports && C.bit <= USBH_HPORTS) {
            b = USBH_PREF_HUB | hw << 8 | C.bit;
            if ((C.aux & WPC_CONNECTION) != 0u) {     /* H9-H10 and H9r (A2.1 rule 1: PORT_ENABLE decides a live child's case) */
                usbh_port_change(b, (C.wps & WPS_CONNECTION) != 0u, (C.wps & WPS_ENABLE) != 0u, C.wps, C.aux);
            }
            if ((C.aux & WPC_OVER_CURRENT) != 0u) {
                usbh_log(USBH_REC_PORT, USBH_NONE8, b, C.wps, C.aux, USBH_PEV_OC, 0u, 0u);   /* not re-powered (D9.8) */
            }
        }
        h->pend &= (uint16_t)~(1u << C.bit);
        C.phase = HC_NEXT;
        S.o[0].kind = OP_NONE;
        return 1;
    default:
        C.kind = J_NONE;
        return 1;
    }
}

/* ---- J_ENUM's hub phases ------------------------------------------------------------------------------------------------ */
static void usbh_dev_speed_from_wps(uint32_t wps)          /* H8: bit 9 LS, else bit 10 HS, else FS (Table 11-21) -> W5's IDs (A10) */
{
    if ((wps & WPS_LOW_SPEED) != 0u) {
        usbh_enum_after_reset(USBH_SPD_LS, S.spd_ls);
    } else if ((wps & WPS_HIGH_SPEED) != 0u) {
        usbh_enum_after_reset(USBH_SPD_HS, S.spd_hs);
    } else {
        usbh_enum_after_reset(USBH_SPD_FS, S.spd_fs);
    }
}

static int usbh_enum_hub_phases(void)
{
    usbh_op_t *o = &S.o[0];
    uint32_t ws = C.ws, hw, port, v, r;
    usbh_slot_t *d = ws != USBH_NONE8 ? &S.s[ws] : NULL;

    switch (C.phase) {
    /* H8, the reset of a hub port (the token of E1a taken first, by the caller) */
    case HR_SET:
        hw = usbh_hub_ws();
        port = usbh_hub_port();
        C.try_ = 0u;
        C.t_ref = usbh_hw_now();
        C.phase = HR_WAIT;
        usbh_pipe_arm(hw, 0u);
        usbh_hreq(hw, 8u, RT_H2D_CLS_OTH, RQ_SET_FEATURE, PF_RESET, port, 0u);
        return 1;
    case HR_WAIT:
        hw = usbh_hub_ws();
        port = usbh_hub_port();
        if (o->kind == OP_XFER) {                         /* SetPortFeature(PORT_RESET) answered */
            r = (uint32_t)usbh_hub_result();
            if ((int)r == 0) {
                return 1;
            }
            if ((int)r < 0) {
                usbh_abandon(USBH_STEP_H | 8u, o->code, 2u);
                return 1;
            }
            usbh_hub_wait_bit(hw, port, C.t_ref + usbh_ms(USBH_RESET_MS));
            return 1;
        }
        if (o->code == CC_TIMEOUT) {
            usbh_abandon(USBH_STEP_H | 8u, 0u, 1u);
            return 1;
        }
        C.phase = HR_GPS;
        C.try_ = 0u;
        usbh_hreq(hw, 8u, RT_D2H_CLS_OTH, RQ_GET_STATUS, 0u, port, 4u);
        return 1;
    case HR_GPS:
        hw = usbh_hub_ws();
        port = usbh_hub_port();
        r = (uint32_t)usbh_hub_result();
        if ((int)r == 0) {
            return 1;
        }
        if ((int)r < 0) {
            usbh_abandon(USBH_STEP_H | 8u, o->code, 2u);
            return 1;
        }
        C.wps = (uint16_t)usbh_stat_wps(hw);
        C.wpc = (uint16_t)usbh_stat_wpc(hw);
        S.s[hw].pend &= (uint16_t)~(1u << port);
        if ((C.wpc & WPC_RESET) == 0u) {                 /* another change: wait again for C_PORT_RESET */
            C.phase = HR_WAIT;
            o->kind = OP_NONE;
            usbh_hub_wait_bit(hw, port, C.t_ref + usbh_ms(USBH_RESET_MS));
            return 1;
        }
        C.phase = HR_CLR;
        usbh_hreq(hw, 8u, RT_H2D_CLS_OTH, RQ_CLEAR_FEATURE, PF_C_RESET, port, 0u);
        return 1;
    case HR_CLR:
        hw = usbh_hub_ws();
        r = (uint32_t)usbh_hub_result();
        if ((int)r == 0) {
            return 1;
        }
        usbh_hub_rest(hw);
        if ((int)r < 0 || (C.wps & WPS_ENABLE) == 0u) {
            usbh_abandon(USBH_STEP_H | 8u, o->code, 1u);  /* PORT_ENABLE must read 1 */
            return 1;
        }
        usbh_dev_speed_from_wps(C.wps);
        return 1;

    /* H1-H6, the hub's configuration (D9.3's order) */
    case HB_H1:
        if (d->depth >= USBH_MAX_DEPTH) {                 /* a sixth hub in a path: not enumerated, a deep note */
            usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_DEEP, d->depth, 0u, 0u, 0u, 0u);
            usbh_abandon(USBH_STEP_H | 1u, 0u, 1u);
            return 1;
        }
        C.try_ = 0u;
        C.phase = HB_H2;
        usbh_hreq(ws, 1u, RT_H2D_STD_DEV, RQ_SET_CONFIGURATION, d->cfgval, 0u, 0u);   /* slot Addressed, EP0 alone (D9.3 (1)) */
        return 1;
    case HB_H2:
        r = (uint32_t)usbh_hub_result();
        if ((int)r == 0) {
            return 1;
        }
        if ((int)r < 0) {
            usbh_hub_abandon_tree(ws, 1u, o->code);
            return 1;
        }
        d->hcfg_cc = o->code;
        C.phase = HB_H3;
        usbh_hreq(ws, 2u, RT_D2H_CLS_DEV, RQ_GET_DESCRIPTOR, DT_HUB << 8, 0u, HUB_DESC_LEN);   /* GetHubDescriptor */
        return 1;
    case HB_H3:
        r = (uint32_t)usbh_hub_result();
        if ((int)r == 0) {
            return 1;
        }
        if ((int)r < 0 || usbh_buf8(ws, 0u) < 9u || usbh_buf8(ws, 1u) != DT_HUB) {
            usbh_hub_abandon_tree(ws, 2u, o->code);           /* no further request; Disable Slot by the removal */
            return 1;
        }
        d->nports = (uint8_t)usbh_buf8(ws, 2u);
        d->chars = (uint16_t)(usbh_buf8(ws, 3u) | usbh_buf8(ws, 4u) << 8);
        d->p2pg = (uint8_t)usbh_buf8(ws, 5u);
        d->ttt = (uint8_t)(d->cls == USBH_SPD_HS ? (d->chars >> 5) & 3u : 0u);
        d->proto = d->dclass[2];
        if (d->nports == 0u) {
            usbh_hub_abandon_tree(ws, 2u, 0u);
            return 1;
        }
        if (d->nports > USBH_MAX_PORTS_HUB) {
            usbh_log(USBH_REC_NOTE, ws, USBH_NOTE_PORT16, d->nports, 0u, 0u, 0u, 0u);
        }
        C.phase = HB_H5;
        C.bit = 0u;
        usbh_cfg_ep(ws, 1u);                             /* H3: Hub 1, ports, TTT, MTT 0; the first Configure Endpoint */
        return 1;
    case HB_H5:
        if (C.bit == 0u) {
            d->hce_cc = o->code;
            if (o->code != CC_SUCCESS) {                 /* no request of any kind to the hub (D9.3 (4); C-3) */
                d->cfg_failed = 1u;
                usbh_hub_abandon_tree(ws, 3u, o->code);
                return 1;
            }
            d->configured = 1u;
            d->counted = 1u;
            S.nhub++;
            usbh_log(USBH_REC_HUB, ws, d->nports, d->chars, d->ttt | (uint32_t)d->p2pg * 2u << 8,
                     d->proto | (uint32_t)d->p[0].ival << 8, d->hcfg_cc | (uint32_t)d->hce_cc << 8, 0u);
            C.try_ = 0u;
        } else {
            r = (uint32_t)usbh_hub_result();
            if ((int)r == 0) {
                return 1;
            }
            if ((int)r < 0) {
                usbh_hub_abandon_tree(ws, 5u, o->code);
                return 1;
            }
        }
        if (d->nports <= USBH_MAX_PORTS_HUB && C.bit < d->nports) {
            C.bit++;                                     /* H5: SetPortFeature(PORT_POWER) to every port */
            usbh_hreq(ws, 5u, RT_H2D_CLS_OTH, RQ_SET_FEATURE, PF_POWER, C.bit, 0u);
            return 1;
        }
        C.phase = HB_H5T;
        usbh_op_timer(0u, (uint32_t)d->p2pg * 2u);
        return 1;
    case HB_H5T:                                          /* H6: ring A armed; the dev and if records */
        usbh_pipe_arm(ws, 0u);
        usbh_dev_records(ws);
        usbh_hport(C.pref)->queued = 0u;
        C.kind = J_NONE;
        S.o[0].kind = OP_NONE;
        return 1;

    /* E15's wait for the disconnect, on a hub port (U7) */
    case EN_E15W:
        hw = usbh_hub_ws();
        port = usbh_hub_port();
        if (o->kind == OP_XFER || o->kind == OP_NONE) {
            usbh_hub_wait_bit(hw, port, d->rd_t + usbh_ms(USBH_DROP_MS));
            return 1;
        }
        if (o->code == CC_TIMEOUT) {
            usbh_e15_wait_end(ws);                       /* no disconnect by the bound: rule 2's rd=stall, else revision 5's outcome */
            return 1;
        }
        C.phase = HB_W_GPS;
        C.try_ = 0u;
        usbh_hreq(hw, 8u, RT_D2H_CLS_OTH, RQ_GET_STATUS, 0u, port, 4u);
        return 1;
    case HB_W_GPS:
        hw = usbh_hub_ws();
        port = usbh_hub_port();
        r = (uint32_t)usbh_hub_result();
        if ((int)r == 0) {
            return 1;
        }
        C.wps = (uint16_t)usbh_stat_wps(hw);
        C.wpc = (uint16_t)usbh_stat_wpc(hw);
        S.s[hw].pend &= (uint16_t)~(1u << port);
        C.phase = HB_W_CLR;
        if ((C.wpc & WPC_CONNECTION) != 0u) {
            usbh_hreq(hw, 8u, RT_H2D_CLS_OTH, RQ_CLEAR_FEATURE, PF_C_CONNECTION, port, 0u);
            return 1;
        }
        o->kind = OP_NONE;
        return usbh_enum_hub_phases();
    case HB_W_CLR:
        hw = usbh_hub_ws();
        usbh_hub_rest(hw);
        v = C.wps;
        if ((v & WPS_CONNECTION) == 0u) {
            usbh_port_change(C.pref, 0u, 0u, C.wps, C.wpc);   /* sets the abort: rd=usbh_dropped (enum_run's E15W) */
            C.phase = EN_E15W;
            o->kind = OP_NONE;
            return 0;
        }
        if ((C.wpc & WPC_CONNECTION) != 0u) {
            /* H9r at E15's wait's port read (A2.1 rule 1; revision 5 acted here only on a disconnect): connected and not enabled with the
             * child live - a detach then an attach, the abort set (rd=dropped); enabled - note cconn, the child kept, the wait goes on */
            usbh_port_change(C.pref, 1u, (v & WPS_ENABLE) != 0u, C.wps, C.wpc);
            if (C.abort) {
                C.phase = EN_E15W;
                o->kind = OP_NONE;
                return 0;
            }
        }
        C.phase = EN_E15W;
        o->kind = OP_NONE;
        return usbh_enum_hub_phases();

    /* the abandonment's hub-port disable (spec 6.6, C2-5) and its escalation (C3-5) */
    case AB_DIS:
        if (o->code == CC_SUCCESS) {
            if (C.ab_up) {                               /* the escalated disable done: the token released, the hub tree removed */
                S.token = 0u;
                usbh_hub_abandon_tree(C.aux2, 3u, 0u);
                return 1;
            }
            usbh_enum_finish();
            return 1;
        }
        if (C.try_ == 0u) {
            C.try_ = 1u;
            usbh_ctl_begin(0u, o->ws, RT_H2D_CLS_OTH, RQ_CLEAR_FEATURE, PF_ENABLE, C.rq_idx, 0u);
            return 1;
        }
        /* the disable failed after its retry: the hub and its subtree abandoned, the hub's own upstream port disabled */
        hw = o->ws;
        C.aux2 = hw;
        C.try_ = 0u;
        C.ab_up = 1u;
        if (S.s[hw].parent == USBH_NONE8) {
            usbh_portsc_write(S.s[hw].root, PS_PED);
            if ((usbh_portsc(S.s[hw].root) & PS_PED) != 0u) {
                usbh_dead(USBH_WHY_PED);
                return 1;
            }
            S.token = 0u;
            usbh_hub_abandon_tree(hw, 3u, 0u);
            return 1;
        }
        C.rq_idx = S.s[hw].pport;
        usbh_ctl_begin(0u, S.s[hw].parent, RT_H2D_CLS_OTH, RQ_CLEAR_FEATURE, PF_ENABLE, S.s[hw].pport, 0u);
        return 1;
    default:
        C.kind = J_NONE;
        S.o[0].kind = OP_NONE;
        return 1;
    }
}

int usbh_hub_run(void)
{
    if (C.kind == J_HUBCHG) {
        return usbh_hubchg_run();
    }
    return usbh_enum_hub_phases();
}
