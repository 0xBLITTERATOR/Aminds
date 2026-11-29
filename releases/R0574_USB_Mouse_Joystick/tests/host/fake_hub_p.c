/*
 * fake_hub_u.c - R0568 Gate 3 (spec revision 5, 11.1): the hub models - a HS hub of N ports (default 4), single TT (protocol 1) or
 * multiple (2), its TTT, bPwrOn2PwrGood and status bInterval; port state per USB 2.0 Table 11-21/11-22 (connection, enable, a reset
 * taking 15 ms, power, the speed bits, change bits held until cleared); GetHubDescriptor answered with garbage while unconfigured (a
 * VIOLATION); its TT (the busy non-periodic buffer of C-4); an external FS hub, routed by the Route String's second field. Also the
 * scenario's topology and timeline (connects, detaches, the Competition Pro's drop). Model in force: Opus 5.5.
 * Revision 6 (B9, ADR-0090 A2.8): F2, a detach and an attach folded into one hub status period (the port reads conn 1, en 0, c_conn 1 -
 * wPortStatus 0x0101, wPortChange 0x0001 - the device back in the Default state, address 0, to be reset; USB 2.0 §11.24.2.7.1.2, PDF
 * p.456, §11.24.2.7.2.1, PDF p.459, S2's #35 [OBS]): while it is away the hub reports nothing for the port (one status period hides the
 * transient), so the change is seen once, at the device's return; the Competition Pro's drop, folded or at every attach; N47's
 * C_PORT_CONNECTION raised at the start of a port reset. The status-change bitmap reports a port whenever ANY of its C_ bits is set
 * (USB 2.0 §11.12.4, PDF p.367): fu_hub_bitmap already did so before revision 6 (re-read at Gate 3 on A2, recorded).
 */
#include "fake_p.h"
#include "usb_host.h"

#include <string.h>

fu_dev_t fu_devs[FU_MAXDEV];
static const fu_scenario_t *SC;
static int ndevs;

typedef struct {
    int conn, en, pw, rst, c_conn, c_en, c_rst, c_oc;
    uint64_t rst_end;
} fu_hport_t;

typedef struct {
    int dev, nports, proto, bint, ttt, p2pg, configured, stall_left, dis_stall_left;
    int tt_busy;
    uint32_t tt_wvalue;
    fu_hport_t p[16];
} fu_hub_t;

static fu_hub_t hubs[FU_MAXHUB];
static int nhubs;
static int oc_done, ctt_n, cconn_done;
int fu_ctt_count(void) { return ctt_n; }
static fu_devspec_t spec[FU_MAXDEV];
static int spec_dev[FU_MAXDEV];

int fu_hub_dev(int h) { return hubs[h].dev; }
/* R0573 (T-KBD): the Clear_TT_Buffer log, the spec devices' indices and the unplug */
static fk_ctt_t ctt_log[64];
static int nctt_log;
int fk_nctt(void) { return nctt_log; }
const fk_ctt_t *fk_ctt(int i) { return &ctt_log[i]; }
int fk_specdev(int i) { return spec_dev[i]; }
void fk_unplug(int i) { spec[i].detach_ms = (int)fu_now_ms() > 0 ? (int)fu_now_ms() : 1; }
/* N21: the internal hub leaves (its ports unpowered, unconfigured, every child gone) and comes back as from power-on */
void fu_hub_detach(int h)
{
    int p, d;
    hubs[h].configured = 0;
    hubs[h].tt_busy = 0;
    for (p = 0; p < 16; p++) memset(&hubs[h].p[p], 0, sizeof hubs[h].p[p]);
    for (d = 0; d < ndevs; d++) {
        if (fu_devs[d].used && fu_devs[d].parent == h) {
            fu_devs[d].connected = 0; fu_devs[d].enabled = 0; fu_devs[d].at0 = 0; fu_devs[d].addr = 0; fu_devs[d].cfg = 0;
        }
    }
    fu_devs[hubs[h].dev].connected = 0; fu_devs[hubs[h].dev].enabled = 0; fu_devs[hubs[h].dev].at0 = 0; fu_devs[hubs[h].dev].addr = 0;
    fu_devs[hubs[h].dev].cfg = 0;
}
int fu_hub_nports(int h) { return hubs[h].nports; }
int fu_hub_proto(int h) { return hubs[h].proto; }
int fu_hub_bint(int h) { return hubs[h].bint; }

static int add_dev(int kind, int parent, int port)
{
    int d = ndevs++;
    memset(&fu_devs[d], 0, sizeof fu_devs[d]);
    fu_devs[d].used = 1;
    fu_devs[d].kind = kind;
    fu_devs[d].parent = parent;
    fu_devs[d].port = port;
    fu_devs[d].hubi = -1;
    fu_devs[d].speed = (kind == DK_HUB_HS || kind == DK_HIDBIG) ? SPD_HS : (kind == DK_KBD || kind == DK_MOUSE || kind == DK_KBD3 || kind == DK_SHORT || kind == DK_KBD2 || kind == DK_MOUSE8 || kind == DK_MOUSE2) ? SPD_LS : SPD_FS;
    if (kind == DK_HUB_HS || kind == DK_HUB_FS) {
        int h = nhubs++;
        memset(&hubs[h], 0, sizeof hubs[h]);
        hubs[h].dev = d;
        hubs[h].nports = 4;
        hubs[h].proto = kind == DK_HUB_HS ? 1 : 0;
        hubs[h].bint = kind == DK_HUB_HS ? 0x0C : 0xFF;
        hubs[h].ttt = 1;
        hubs[h].p2pg = 50;
        fu_devs[d].hubi = h;
    }
    return d;
}

void fu_hub_reset_models(const fu_scenario_t *sc)
{
    int i, d;

    SC = sc;
    oc_done = 0; ctt_n = 0; cconn_done = 0; nctt_log = 0;
    memset(fu_devs, 0, sizeof fu_devs);
    ndevs = 0;
    nhubs = 0;
    if (!sc->no_hub) {
        d = add_dev(DK_HUB_HS, -1, 1);                    /* the internal hub on root port 1 */
        if (sc->hub_ports) hubs[0].nports = sc->hub_ports;
        if (sc->hub_proto) hubs[0].proto = sc->hub_proto;
        if (sc->hub_bint) hubs[0].bint = sc->hub_bint;
        hubs[0].stall_left = sc->hub_stall_once;
        hubs[0].dis_stall_left = sc->hub_disable_stall;
    } else {
        d = add_dev(sc->root_dev_kind ? sc->root_dev_kind : DK_KBD, -1, 1);
    }
    fu_devs[d].connected = 1;
    for (i = 0; i < sc->ndev && i < FU_MAXDEV - 1; i++) {
        spec[i] = sc->dev[i];
        spec_dev[i] = add_dev(spec[i].kind, spec[i].parent, spec[i].port);
        fu_devs[spec_dev[i]].connected = 0;
        if (spec[i].pro_variant_d) fu_devs[spec_dev[i]].pending_drop = -1;
    }
}

int fu_dev_spec_keys(int d) { int i; for (i = 0; i < SC->ndev; i++) if (spec_dev[i] == d) return spec[i].keys_if; return 0; }
int fu_dev_spec_nak(int d) { int i; for (i = 0; i < SC->ndev; i++) if (spec_dev[i] == d) return spec[i].nak_all; return 0; }
int fu_dev_find(int parent, int port)
{
    int d;
    for (d = 0; d < ndevs; d++) {
        if (fu_devs[d].used && fu_devs[d].parent == parent && fu_devs[d].port == port && fu_devs[d].connected) return d;
    }
    return -1;
}

static int hub_of(int d) { return fu_devs[d].hubi; }

static void at0_check(void)
{
    int d, n = 0;
    for (d = 0; d < ndevs; d++) if (fu_devs[d].used && fu_devs[d].connected && fu_devs[d].at0) n++;
    if (n > 1) fu_vio("two devices at address 0 at once");
}

/* F2: the device leaves the bus; the hub's port state is left as it was until fold_back (one status period hides the transient) */
static void fold_depart(int d, uint64_t back)
{
    fu_devs[d].connected = 0;
    fu_devs[d].enabled = 0;
    fu_devs[d].at0 = 0;
    fu_devs[d].addr = 0;
    fu_devs[d].cfg = 0;
    fu_devs[d].fold_pending = 1;
    fu_devs[d].fold_back = back;
}

void fu_hub_tick(void)
{
    int h, p, i, d;
    uint64_t ms = fu_now_ms();

    /* the timeline: connects and detaches of the scenario's devices */
    for (i = 0; i < SC->ndev; i++) {
        d = spec_dev[i];
        h = spec[i].parent;
        if (h < 0 || h >= nhubs) continue;
        p = spec[i].port;
        if (fu_devs[d].fold_pending && fu_t >= fu_devs[d].fold_back) {     /* F2: back, the change folded: conn 1, en 0, c_conn 1 */
            fu_devs[d].fold_pending = 0;
            fu_devs[d].connected = 1;
            fu_devs[d].enabled = 0;
            fu_devs[d].at0 = 0;
            fu_devs[d].addr = 0;
            fu_devs[d].cfg = 0;
            hubs[h].p[p].conn = 1;
            hubs[h].p[p].en = 0;
            hubs[h].p[p].c_conn = 1;
            if (spec[i].drop_every && spec[i].kind == DK_PRO) fu_devs[d].pending_drop = -1;
            continue;
        }
        if (fu_devs[d].fold_pending) continue;
        if (fu_devs[d].connected && spec[i].fold_at_ms && ms >= (uint64_t)spec[i].fold_at_ms) {   /* F2: departs, unseen by the hub */
            spec[i].fold_at_ms = 0;
            fold_depart(d, fu_t + FU_MS(spec[i].fold_ms) + (uint64_t)spec[i].fold_us * 54u);
            continue;
        }
        if (!fu_devs[d].connected && fu_devs[d].gone_at == 0u && ms >= (uint64_t)spec[i].at_ms && hubs[h].p[p].pw
            && fu_devs[hubs[h].dev].connected) {
            fu_devs[d].connected = 1;
            hubs[h].p[p].conn = 1;
            hubs[h].p[p].c_conn = 1;
        }
        if (fu_devs[d].connected && spec[i].detach_ms && ms >= (uint64_t)spec[i].detach_ms && fu_devs[d].gone_at == 0u) {
            fu_devs[d].gone_at = ms;
            fu_devs[d].ident2 = 0;                       /* R0574: a user unplug and replug returns 0079:181C (S2b #54-#59) */
        }
        if (fu_devs[d].connected && fu_devs[d].pending_drop > 0 && ms >= (uint64_t)fu_devs[d].pending_drop) {
            fu_devs[d].pending_drop = 0;
            if (fu_devs[d].kind == DK_PRO) fu_devs[d].ident2 = 1;   /* R0574: it returns as 0738:2217 (S2b #35) */
            if (spec[i].fold_ms) {                       /* the drop folded (N36, N45): back fold_ms later, the hub reporting once */
                fold_depart(d, fu_t + FU_MS(spec[i].fold_ms) + (uint64_t)spec[i].fold_us * 54u);
                continue;
            }
            fu_devs[d].gone_at = ms;
        }
        if (fu_devs[d].connected && fu_devs[d].gone_at != 0u) {
            fu_devs[d].connected = 0;
            fu_devs[d].enabled = 0;
            fu_devs[d].at0 = 0;
            fu_devs[d].addr = 0;
            hubs[h].p[p].conn = 0;
            hubs[h].p[p].en = 0;
            hubs[h].p[p].c_conn = 1;
            if (spec[i].reconnect_ms) spec[i].at_ms = (int)(ms + (uint64_t)spec[i].reconnect_ms);
            if (spec[i].detach_ms && ms >= (uint64_t)spec[i].detach_ms) spec[i].detach_ms = 0;
            if (spec[i].reconnect_ms) { fu_devs[d].gone_at = 0u; spec[i].reconnect_ms = 0; }
            if (spec[i].cycle_ms) {                      /* N19, N26: back in 100 ms, out again cycle_ms later */
                spec[i].at_ms = (int)(ms + 100u);
                spec[i].detach_ms = (int)(ms + 100u + (uint64_t)spec[i].cycle_ms);
                fu_devs[d].gone_at = 0u;
            }
            if (spec[i].pro_variant_d) spec[i].pro_variant_d = 0;
        }
    }
    if (SC->oc_ms && ms >= (uint64_t)SC->oc_ms && SC->oc_port > 0 && nhubs > 0 && !hubs[0].p[SC->oc_port].c_oc && !oc_done) {
        oc_done = 1;                                    /* N17: over-current on the internal hub's port: power lost, the change bit set */
        hubs[0].p[SC->oc_port].c_oc = 1;
        hubs[0].p[SC->oc_port].pw = 0;
    }
    for (h = 0; h < nhubs; h++) {
        for (p = 1; p <= hubs[h].nports && p < 16; p++) {
            fu_hport_t *q = &hubs[h].p[p];
            if (q->rst && fu_t >= q->rst_end) {
                q->rst = 0;
                q->c_rst = 1;
                d = fu_dev_find(h, p);
                if (d >= 0) {
                    q->en = 1;
                    fu_devs[d].enabled = 1;
                    fu_devs[d].at0 = 1;
                    /* a bus reset re-initialises the device's data toggles (USB 2.0 9.1.1.4, the Default state; Gate 3 fix: a re-plugged
                     * device kept its old toggles) */
                    memset(fu_devs[d].toggle, 0, sizeof fu_devs[d].toggle);
                    memset(fu_devs[d].host_reset, 0, sizeof fu_devs[d].host_reset);
                    fu_devs[d].next_report_ms = 0;
                    at0_check();
                }
            }
        }
    }
}

int fu_hub_bitmap(int hd, uint8_t *buf, uint32_t *len)
{
    int h = hub_of(hd), p;
    uint32_t bm = 0u;

    if (h < 0 || !hubs[h].configured) return 0;
    for (p = 1; p <= hubs[h].nports && p < 16; p++) {
        fu_hport_t *q = &hubs[h].p[p];
        if (q->c_conn || q->c_en || q->c_rst || q->c_oc) bm |= 1u << p;
    }
    if (bm == 0u) return 0;
    buf[0] = (uint8_t)bm;
    buf[1] = (uint8_t)(bm >> 8);
    *len = hubs[h].nports < 8 ? 1u : 2u;
    return 1;
}

/* the hub's TT: a split to a LS/FS child is refused while its non-periodic buffer is busy (C-4) */
int fu_hub_tt_of(int d);
static int tt_hub_of(int d) { return fu_hub_tt_of(d); }
int fu_hub_tt_of(int d)
{
    int x = d;
    while (fu_devs[x].parent >= 0) {
        int hd = hubs[fu_devs[x].parent].dev;
        if (fu_devs[hd].speed == SPD_HS) return fu_devs[x].parent;
        x = hd;
    }
    return -1;
}

int fu_hub_tt_ok(int d, const uint32_t *slotctx, int *busy)
{
    int h = tt_hub_of(d);
    (void)slotctx;
    *busy = 0;
    if (h < 0) return 1;
    if (hubs[h].tt_busy) { *busy = 1; return 0; }
    return 1;
}

void fu_hub_tt_fail(int d, uint32_t setup0, int dir_in)
{
    int h = tt_hub_of(d);
    (void)setup0;
    if (h < 0) return;
    hubs[h].tt_busy = 1;
    hubs[h].tt_wvalue = (uint32_t)(fu_devs[d].addr & 0x7F) << 4 | (dir_in ? 0x8000u : 0u);
}

int fu_dev_std(int d, uint32_t s0, uint32_t s1, uint8_t *buf, uint32_t *len, int *stall);

int fu_hub_control(int d, uint32_t s0, uint32_t s1, uint8_t *buf, uint32_t *len, int *stall)
{
    int h = hub_of(d), p;
    uint32_t rt = s0 & 0xFFu, rq = (s0 >> 8) & 0xFFu, wv = s0 >> 16, wi = s1 & 0xFFFFu, wl = s1 >> 16;
    fu_hport_t *q;

    *stall = 0;
    if ((rt & 0x60u) == 0u) {                               /* standard: the device side */
        int r = fu_dev_std(d, s0, s1, buf, len, stall);
        if (rq == RQ_SET_CONFIGURATION && !*stall) hubs[h].configured = wv != 0u;
        return r;
    }
    if (hubs[h].stall_left > 0 && rq == RQ_GET_STATUS && rt == RT_D2H_CLS_OTH) {
        hubs[h].stall_left--;
        *stall = 1;
        return 1;
    }
    if (rt == RT_D2H_CLS_DEV && rq == RQ_GET_DESCRIPTOR) {
        uint8_t dd[16];
        uint32_t n = 9u;
        if (!hubs[h].configured) { fu_vio("GetHubDescriptor to an unconfigured hub"); memset(buf, 0xA5, wl); *len = wl; return 1; }
        dd[0] = 9u; dd[1] = DT_HUB; dd[2] = (uint8_t)hubs[h].nports;
        dd[3] = (uint8_t)(1u | (uint32_t)hubs[h].ttt << 5); dd[4] = 0u;     /* per-port power switching; TTT */
        dd[5] = (uint8_t)hubs[h].p2pg; dd[6] = 100u; dd[7] = 0u; dd[8] = 0xFFu;
        memcpy(buf, dd, n);
        *len = n;
        return 1;
    }
    if (rt == RT_D2H_CLS_DEV && rq == RQ_GET_STATUS) { memset(buf, 0, 4); *len = 4u; return 1; }
    if (rt == RT_H2D_CLS_DEV && rq == RQ_CLEAR_FEATURE) { *len = 0u; return 1; }
    p = (int)wi;
    if (p < 1 || p > hubs[h].nports || p >= 16) {
        if (!(rt == RT_H2D_CLS_OTH && rq == RQ_CLEAR_TT_BUFFER)) { *stall = 1; return 1; }
    }
    q = &hubs[h].p[p < 16 ? p : 0];
    if (rt == RT_D2H_CLS_OTH && rq == RQ_GET_STATUS) {
        uint32_t st = (uint32_t)(q->conn ? WPS_CONNECTION : 0u) | (q->en ? WPS_ENABLE : 0u) | (q->rst ? WPS_RESET : 0u)
                      | (q->c_oc && !q->pw ? WPS_OVER_CURRENT : 0u)
                      | (q->pw ? WPS_POWER : 0u);
        uint32_t ch = (uint32_t)(q->c_conn ? WPC_CONNECTION : 0u) | (q->c_en ? WPC_ENABLE : 0u) | (q->c_rst ? WPC_RESET : 0u)
                      | (q->c_oc ? WPC_OVER_CURRENT : 0u);
        int cd = fu_dev_find(h, p);
        if (cd >= 0 && q->conn) {
            if (fu_devs[cd].speed == SPD_LS) st |= WPS_LOW_SPEED;
            else if (fu_devs[cd].speed == SPD_HS) st |= WPS_HIGH_SPEED;
        }
        buf[0] = (uint8_t)st; buf[1] = (uint8_t)(st >> 8); buf[2] = (uint8_t)ch; buf[3] = (uint8_t)(ch >> 8);
        *len = 4u;
        return 1;
    }
    if (rt == RT_H2D_CLS_OTH && rq == RQ_SET_FEATURE) {
        *len = 0u;
        if (wv == PF_POWER) { q->pw = 1; return 1; }
        if (wv == PF_RESET) {
            int cd = fu_dev_find(h, p);
            if (SC->cconn_reset_kind && !cconn_done && cd >= 0 && fu_devs[cd].kind == SC->cconn_reset_kind) {
                cconn_done = 1;                         /* N47: C_PORT_CONNECTION raised at the reset's start, left set by H8 */
                q->c_conn = 1;
            }
            if (q->conn) { q->rst = 1; q->rst_end = fu_t + FU_MS(15); q->en = 0; }
            return 1;
        }
        if (wv == 21u) fu_vio("SetPortFeature(PORT_TEST)");
        *stall = 1;
        return 1;
    }
    if (rt == RT_H2D_CLS_OTH && rq == RQ_CLEAR_FEATURE) {
        *len = 0u;
        if (wv == PF_ENABLE) {
            int cd = fu_dev_find(h, p);
            if (hubs[h].dis_stall_left > 0) { hubs[h].dis_stall_left--; *stall = 1; return 1; }
            q->en = 0;
            if (cd >= 0) { fu_devs[cd].enabled = 0; fu_devs[cd].at0 = 0; }
            return 1;
        }
        if (wv == PF_C_CONNECTION) { q->c_conn = 0; return 1; }
        if (wv == PF_C_ENABLE) { q->c_en = 0; return 1; }
        if (wv == PF_C_RESET) { q->c_rst = 0; return 1; }
        if (wv == PF_C_OVER_CURRENT) { q->c_oc = 0; return 1; }
        if (wv == PF_C_SUSPEND) return 1;
        *stall = 1;
        return 1;
    }
    if (rt == RT_H2D_CLS_OTH && rq == RQ_CLEAR_TT_BUFFER) {
        *len = 0u;
        ctt_n++;
        if (nctt_log < 64) { ctt_log[nctt_log].wv = wv; ctt_log[nctt_log].tt_busy = hubs[h].tt_busy; ctt_log[nctt_log].expect = hubs[h].tt_wvalue; ctt_log[nctt_log].ms = fu_now_ms(); nctt_log++; }
        if (wi != 1u) fu_vio("ClearTTBuffer with wIndex %u", wi);
        if (hubs[h].tt_busy && wv != hubs[h].tt_wvalue) fu_vio("a ClearTTBuffer with a wValue not of the failed transaction (0x%x, want 0x%x)", wv, hubs[h].tt_wvalue);
        hubs[h].tt_busy = 0;
        return 1;
    }
    *stall = 1;
    return 1;
}
