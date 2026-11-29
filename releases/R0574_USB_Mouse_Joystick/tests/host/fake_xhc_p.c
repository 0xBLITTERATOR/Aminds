/*
 * fake_xhc_k.c - R0573 Gate 3 (T-KBD): a COPY of R0568's fake_xhc_u.c (not edited) with, marked "R0573": the OUT data stage in the control model
 * (immediate data, Transfer Type and IDT checked, the TRBs read from the non-coherent DRAM as before), the keyboard devices' class requests with
 * their per-request failures and the failed stage's direction handed to the TT model, the harness hooks and the cells accessor.
 * Original header (as fake_xhc_u.c): R0568 Gate 3 (spec revision 5, 11.1, 11.1a B1-B2): the xHCI controller the worker's T-ENUM runs against, behind
 * usb_host_hw.h's seam (-DUSBH_HOST_FAKE). Model in force: Opus 5.5. It models, from the spec's statements: the capability, operational
 * and runtime registers with the CNR/HCRST/HCH rules (xHCI p.360, p.365), the xECP chain with the USB 2 capability's PSI dwords per
 * scenario (A27, N33), root port 1 after Run 0x400202E1 with one Port Status Change Event (S1b L22, L19 [OBS]), the command ring
 * and its abort, the transfer rings sampled AT THE DOORBELL, the event ring, the NON-COHERENT DMA (the controller reads only what
 * usbh_hw_clean / usbh_hw_civac pushed, its writes reach the CPU only through usbh_hw_civac), and the VL805 quirks the spec names
 * (TRB_OVERFETCH, EP_CTX_BROKEN_DCS, AVOID_DQ_ON_LINK, VLI_HUB_TT_QUIRK), and B2's convention model in Address Device.
 * Revision 6 (B9, ADR-0090 A2.8), each a recorded mechanism from the primary texts and S2's observations, no ADR-0088 S2 source:
 *   F1 an LS/FS control transfer behind a TT that the device leaves unanswered (it departs) completes STALL, cc 6, on its Data or Status
 *      TRB (USB 2.0 §11.17.1, PDF p.392: three errors through a TT reflected "as a stall status result") - replacing, for a device
 *      behind a TT, the pending TD's Transaction Error at the detach; a root-port device keeps the old behaviour;
 *   F2's root-port form: PORTSC CCS 1, PED 0, CSC 1 and a Port Status Change Event (N44, N48);
 *   F3 an interrupt IN to an absent device behind a TT completes cc 36, Split Transaction Error (xHCI Table 6-90, p.469) [CONV, from S2's
 *      one boot: the observation's cause INF, candidate (c) not excluded]; a root-port device keeps cc 4;
 *   F5 FS periodic TDs behind the TT never completed [CONV, NOT a model of a mechanism]: T-READ2 (p3)'s input only, never a T-ENUM golden
 *      and never a mutant's killer;
 *   the Output Endpoint Context write-back for interrupt endpoints: EP State (dword 0 bits 2:0, Table 6-8, p.413) on every change; TR
 *      Dequeue (dword 2) written as the ring's position only on entering Halted or Stopped, and while Running a value that changes at
 *      every write-back, unrelated to progress [CONV] (Table 6-10, p.416: undefined unless Halted or Stopped).
 */
#include "fake_p.h"
#include "usb_host.h"
#include "usb_host_hw.h"
#include "usb_cells.h"
/* the record formatter of spec 7.2, static in usb_boot.c: included (his G3-F3 "a: i test includono usb_boot.c (Recommended)"), the
 * formatter alone (USB0_FMT_ONLY) */
#define USB0_FMT_ONLY 1
#include "usb_boot.c"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#define DMA     USBH_DMA_BYTES
#define ONES    0xFFFFFFFFu
#define OPB     0x20u          /* caplen */
#define DBB     0x800u
#define RTB     0x600u
#define IRB     (RTB + 0x20u)
#define XECP_B  0x500u

uint64_t fu_t;
static const fu_scenario_t *SC;
const fu_scenario_t *fu_sc;
static uint64_t g_idle_mmio, g_polls_per_s;
void fu_hub_detach(int h);
void fu_dev_reset_once(void);
static char vio_buf[16384];
static size_t vio_n;
static uint8_t g_dram[DMA], g_shadow[DMA], g_cw[DMA / 64u];
static uint32_t g_inv[DMA / 64u];      /* R0573: the worker step in which the CPU last invalidated the line (civac), 0 never */
static uint32_t g_step;                /* the worker step counter (from 1) */
static uint64_t g_mmio_reads;
static int torn_armed;                  /* 0 none, 1 the next event torn, 2 written torn, 3 done (once a scenario) */
static uint64_t torn_pa;
static uint32_t torn_final[3];

void fu_vio(const char *fmt, ...)
{
    va_list ap;
    char line[256];

    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (vio_n + strlen(line) + 2u < sizeof vio_buf && strstr(vio_buf, line) == NULL) {
        vio_n += (size_t)snprintf(vio_buf + vio_n, sizeof vio_buf - vio_n, "%s\n", line);
    }
}

const char *fu_violations(void) { return vio_buf; }
uint64_t fu_now_ms(void) { return fu_t / 54000u; }

/* ---- the seam: time ------------------------------------------------------------------------------------------------------ */
uint64_t fu_cnt_off;
uint64_t usbh_hw_now(void) { return (fu_t++) + fu_cnt_off; }   /* R0574: cnt_off puts the 64-bit counter near its wrap */
uint64_t usbh_hw_freq(void) { return FU_TICK_HZ; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { return pa == FU_PA && len == DMA; }

/* ---- the seam: DMA ----------------------------------------------------------------------------------------------------------- */
static volatile uint8_t *cpu(void) { return (volatile uint8_t *)&usbh_dma[0]; }

uint64_t usbh_hw_pa(const volatile void *p)
{
    const volatile uint8_t *q = p;

    if (q < cpu() || q >= cpu() + DMA) {
        fu_vio("pa() of an address outside usbh_dma");
        return 0u;
    }
    return FU_PA + (uint64_t)(q - cpu());
}

static int in_dma(const volatile void *p, uint32_t n)
{
    const volatile uint8_t *q = p;
    return q >= cpu() && q + n <= cpu() + DMA;
}

static void line_wb(uint64_t a)        /* a dirty CPU line written back to DRAM */
{
    if (memcmp((const void *)(cpu() + a), g_shadow + a, 64) != 0) {
        if (g_cw[a / 64u]) {
            fu_vio("a dirty-line write-back over controller data (line 0x%llx)", (unsigned long long)a);
        }
        memcpy(g_dram + a, (const void *)(cpu() + a), 64);
        memcpy(g_shadow + a, (const void *)(cpu() + a), 64);
    }
}

void usbh_hw_clean(const volatile void *p, uint32_t n)
{
    uint64_t a, e;

    if (!in_dma(p, n)) {
        usbh_state.guard = 1u;        /* the board's guard, as usb_xhci.c's helper sets it */
        return;
    }
    a = (uint64_t)((const volatile uint8_t *)p - cpu()) & ~63ull;
    e = (uint64_t)((const volatile uint8_t *)p - cpu()) + n;
    for (; a < e; a += 64u) {
        line_wb(a);
    }
}

void usbh_hw_civac(const volatile void *p, uint32_t n)
{
    uint64_t a, e;

    if (!in_dma(p, n)) {
        usbh_state.guard = 1u;
        return;
    }
    a = (uint64_t)((const volatile uint8_t *)p - cpu()) & ~63ull;
    e = (uint64_t)((const volatile uint8_t *)p - cpu()) + n;
    for (; a < e; a += 64u) {
        line_wb(a);
        memcpy((void *)(cpu() + a), g_dram + a, 64);
        memcpy(g_shadow + a, g_dram + a, 64);
        g_cw[a / 64u] = 0u;
        g_inv[a / 64u] = g_step;
        if (torn_armed == 2 && ((torn_pa - FU_PA) & ~63ull) == a) {   /* C-5: the torn event's other dwords land now */
            memcpy(g_dram + (torn_pa - FU_PA), torn_final, 12);
            g_cw[a / 64u] = 1u;
            torn_armed = 3;
        }
    }
}

static uint32_t d32(uint64_t pa)
{
    uint32_t v;
    if (pa < FU_PA || pa + 4u > FU_PA + DMA) { fu_vio("a controller access outside usbh_dma (0x%llx)", (unsigned long long)pa); return 0u; }
    memcpy(&v, g_dram + (pa - FU_PA), 4);
    return v;
}

static void dw32(uint64_t pa, uint32_t v)
{
    if (pa < FU_PA || pa + 4u > FU_PA + DMA) { fu_vio("a controller access outside usbh_dma (0x%llx)", (unsigned long long)pa); return; }
    memcpy(g_dram + (pa - FU_PA), &v, 4);
    g_cw[(pa - FU_PA) / 64u] = 1u;
}

static void dwbuf(uint64_t pa, const uint8_t *b, uint32_t n)
{
    uint32_t i;
    if (pa < FU_PA || pa + n > FU_PA + DMA) { fu_vio("a controller write outside usbh_dma"); return; }
    for (i = 0u; i < n; i++) {
        g_dram[pa - FU_PA + i] = b[i];
        g_cw[(pa - FU_PA + i) / 64u] = 1u;
    }
}

/* R0573: a report's data written by the controller into a line the CPU invalidated (civac) EARLIER IN THE SAME worker step: the CPU has not
 * read the line since, so its next read refills it from DRAM and sees the new bytes. This is what makes "re-arm before the copy" (F20) observable:
 * the re-armed TD's report overwrites the bytes the glue has not yet copied. A line the CPU never invalidated (no civac: F21) stays stale. */
static void dwbuf_vis(uint64_t pa, const uint8_t *b, uint32_t n)
{
    uint32_t i;
    dwbuf(pa, b, n);
    for (i = 0u; i < n; i++) {
        uint64_t o = pa - FU_PA + i;
        if (g_inv[o / 64u] == g_step && g_step != 0u) {
            ((volatile uint8_t *)cpu())[o] = b[i];
            g_shadow[o] = b[i];
        }
    }
}

/* ---- the controller's state -------------------------------------------------------------------------------------------- */
typedef struct { int state; uint32_t type, mps, ival; uint64_t deq; int dcs; uint64_t td; int td_set; uint64_t td_due; uint64_t td2; uint64_t ctl_due; uint64_t ctl_trb; } fu_ep_t;
typedef struct {
    int used, state, dev;                 /* state: 1 enabled (default), 2 addressed, 3 configured */
    uint32_t sc[4];                       /* the slot context as taken */
    int hub_taken;
    fu_ep_t ep[32];
    int cfg_failed;
} fu_slot_t;

static fu_slot_t sl[9];
static uint32_t usbcmd, usbsts, config, crcr_lo, dcbaap_lo, dcbaap_hi, iman, erstsz, erstba_lo, erdp_lo, erdp_hi;
static int halted, cnr, in_reset, ran, crr, abort_pending, abort_at_set;
static uint64_t reset_end, cr_deq;
static int cr_rcs;
static uint64_t er_base;
static uint32_t er_size, er_enq, er_deq;
static int er_pcs, er_ok;
static uint32_t portsc[6];
static uint64_t pr_end[6];
static uint64_t erdp_prev;
static int erdp_prev_set;
static uint32_t backlog[1024][4];
static int nback;
static uint32_t pend_cmd[4];
static uint64_t pend_cmd_pa;
static int pend_cmd_set;
static int next_addr = 1;
static int addr_fails_left;
static uint64_t cmd_abort_t;
static int race_done;
static uint32_t late_slot;
static uint64_t late_due;
static uint8_t int_err_done[9][32];
static uint32_t wb_ctr;                 /* the Running TR Dequeue's write-back value [CONV] */
static int root_fold_state;             /* 0 none, 1 departed, 2 back, 3 the second change raised (N48) */
static uint64_t root_fold_back;
static int root_fold_slot;

static uint32_t cap_reg(uint32_t off)
{
    uint32_t p2;

    if (off == 0x00u) return SC->cap0 ? SC->cap0 : 0x01000020u;
    if (off == 0x04u) return 0x05000100u | (SC->slots4 ? 4u : 32u);          /* MaxPorts 5, MaxIntrs 1 */
    if (off == 0x08u) return SC->spb129 ? ((129u >> 5) << 21 | (129u & 31u) << 27) : 0u;
    if (off == 0x10u) return (XECP_B / 4u) << 16 | (SC->csz ? 4u : 0u) | (SC->ppc ? 8u : 0u) | 1u;
    if (off == 0x14u) return DBB;
    if (off == 0x18u) return RTB;
    /* the xECP chain: Legacy at 0x500 (Next 8 dwords), USB 2 at 0x520, USB 3 at 0x540; with next_dw 0 the USB 2 one is last */
    if (SC->xecp33) {
        if (off >= XECP_B && off < RTB) return 1u | 1u << 8;   /* an endless chain of 4-byte steps (64 entries below the runtime
                                                                 * registers; [Gate 3 fix: 16-byte steps ran into 0x600 once the
                                                                 * runtime registers stopped reading as capability space]) */
        return 0u;
    }
    if (off == XECP_B) return 1u | 8u << 8;
    if (SC->next_dw == 0 && !SC->no_usb2) {
        /* N33 (j), (l): USB 3 at 0x520 (Next 8), USB 2 at 0x540 (Next 0, the last) */
        if (off == XECP_B + 0x20u) return 3u << 24 | 8u << 8 | 2u;
        if (off == XECP_B + 0x28u) return 2u | 4u << 8;
        if (off == XECP_B + 0x40u) return 2u << 24 | 0u << 8 | 2u;
        if (off == XECP_B + 0x48u) return 1u | 1u << 8 | (uint32_t)SC->psic << 28;
        if (off == XECP_B + 0x4Cu) return 0u;
        if (off >= XECP_B + 0x50u && off < XECP_B + 0x70u) {
            if (SC->fail_14h_read && off == XECP_B + 0x54u) fu_vio("a read of the USB 2 capability's 14h with Next = 0 (N33 (l))");
            return SC->psi[(off - (XECP_B + 0x50u)) / 4u];
        }
        return 0u;
    }
    if (off == XECP_B + 0x20u) return SC->no_usb2 ? (3u << 24 | 8u << 8 | 2u) : (2u << 24 | (uint32_t)SC->next_dw << 8 | 2u);
    if (off == XECP_B + 0x28u) return SC->no_usb2 ? (2u | 4u << 8) : (1u | 1u << 8 | (uint32_t)SC->psic << 28);
    if (off == XECP_B + 0x2Cu) return 0u;
    if (off >= XECP_B + 0x30u && off < XECP_B + 0x40u) return SC->no_usb2 ? 0u : SC->psi[(off - (XECP_B + 0x30u)) / 4u];
    if (off == XECP_B + 0x40u) return SC->no_usb2 ? 0u : (3u << 24 | 0u << 8 | 2u);
    if (off == XECP_B + 0x48u) return SC->no_usb2 ? 0u : (2u | 4u << 8);
    p2 = 0u;
    return p2;
}

/* ---- events ------------------------------------------------------------------------------------------------------------ */
static void ev_write(const uint32_t t[4])
{
    uint64_t pa = er_base + 16ull * er_enq;
    uint32_t d3 = (t[3] & ~1u) | (uint32_t)er_pcs;

    if (torn_armed == 1) {                /* the torn model (C-5): the cycle dword first, over stale dwords; the other three land just after
                                           * the worker's FIRST civac of the line (usbh_hw_civac), so its first read straddles the write.
                                           * [Gate 3 fix, found by K38 surviving: the rest used to land after the poll and was then never
                                           * written (ctl_tick cleared the state first), so N28 had pinned a stale event's acceptance] */
        dw32(pa + 12u, d3);
        dw32(pa + 0u, 0xDEADBEEFu);
        dw32(pa + 4u, 0xDEADBEEFu);
        dw32(pa + 8u, 0xDEADBEEFu);
        torn_armed = 2;
        torn_pa = pa;
        torn_final[0] = t[0]; torn_final[1] = t[1]; torn_final[2] = t[2];
    } else {
        dw32(pa + 0u, t[0]);
        dw32(pa + 4u, t[1]);
        dw32(pa + 8u, t[2]);
        dw32(pa + 12u, d3);
    }
    er_enq++;
    if (er_enq == er_size) {
        er_enq = 0u;
        er_pcs ^= 1;
    }
}

static void ev_flush(void)
{
    int i;

    while (nback > 0 && er_ok) {
        if ((er_enq + 1u) % er_size == er_deq) {
            if ((er_enq + 2u) % er_size != er_deq) return;
            return;
        }
        if ((er_enq + 2u) % er_size == er_deq) {      /* one slot left: Event Ring Full (a Host Controller Event, code 21) */
            uint32_t e[4] = { 0u, 0u, CC_EVENT_RING_FULL << 24, T_EV_HC << 10 };
            ev_write(e);
            return;
        }
        ev_write(backlog[0]);
        for (i = 1; i < nback; i++) memcpy(backlog[i - 1], backlog[i], 16);
        nback--;
    }
}

static void ev_post(uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3)
{
    if (nback >= 1000) { fu_vio("event backlog overflow"); return; }
    backlog[nback][0] = d0; backlog[nback][1] = d1; backlog[nback][2] = d2; backlog[nback][3] = d3;
    nback++;
    ev_flush();
}

static void ev_cce(uint64_t pa, uint32_t cc, uint32_t slot)
{
    ev_post((uint32_t)pa, (uint32_t)(pa >> 32), cc << 24, T_EV_CCE << 10 | slot << 24);
}

static void ev_xfer(uint64_t pa, uint32_t cc, uint32_t resid, uint32_t slot, uint32_t dci)
{
    ev_post((uint32_t)pa, (uint32_t)(pa >> 32), cc << 24 | (resid & 0xFFFFFFu), T_EV_XFER << 10 | slot << 24 | dci << 16);
}

static void ev_psc(uint32_t port)
{
    ev_post(port << 24, 0u, CC_SUCCESS << 24, T_EV_PSC << 10);
}

/* ---- rings: a TRB read from DRAM (the controller's view), the Link followed ------------------------------------------------ */
static void overfetch_check(uint64_t trb_pa)
{
    uint64_t page = (trb_pa - FU_PA) & ~4095ull;
    uint32_t i;
    for (i = 2048u; i < 4096u; i++) {
        if (g_dram[page + i] != 0u) { fu_vio("TRB_OVERFETCH: the upper half of a ring page is non-zero"); return; }
    }
}

static int trb_at(uint64_t *pa, int *cyc, uint32_t t[4])   /* 1 a TRB produced at *pa (after Links) */
{
    int k;
    for (k = 0; k < 3; k++) {
        t[0] = d32(*pa); t[1] = d32(*pa + 4u); t[2] = d32(*pa + 8u); t[3] = d32(*pa + 12u);
        overfetch_check(*pa);
        if ((int)(t[3] & 1u) != *cyc) return 0;
        if (TRB_TYPE(t[3]) == T_LINK) {
            *pa = ((uint64_t)t[1] << 32 | t[0]) & ~15ull;
            if (t[3] & TRB_TC) *cyc ^= 1;
            continue;
        }
        return 1;
    }
    return 0;
}

static uint64_t trb_next(uint64_t pa) { return pa + 16u; }

/* ---- the topology: the device a slot context names --------------------------------------------------------------------- */
static int dev_of_ctx(const uint32_t *scx)
{
    uint32_t route = scx[0] & 0xFFFFFu, root = (scx[1] >> 16) & 0xFFu, i;
    int d = fu_dev_find(-1, (int)root), p;

    for (i = 0u; i < 5u && d >= 0; i++) {
        p = (int)((route >> (4u * i)) & 0xFu);
        if (p == 0) break;
        if (fu_devs[d].hubi < 0) return -1;
        d = fu_dev_find(fu_devs[d].hubi, p);
    }
    return d;
}

static int slot_of_dev(int d)
{
    int i;
    for (i = 1; i <= 8; i++) if (sl[i].used && sl[i].dev == d && sl[i].state >= 2) return i;
    return 0;
}

/* the TT path (spec 11.1): a LS/FS device behind the HS hub is reached only with the right parent fields */
static int tt_path_ok(int s)
{
    int d = sl[s].dev, par, hs;
    uint32_t want_route, psl, pport;

    if (d < 0 || fu_devs[d].speed == SPD_HS) return 1;
    par = fu_devs[d].parent;
    if (par < 0) return 1;                       /* a root-port device */
    /* the HS hub isolating it: walk up while the parent hub is not HS */
    hs = d;
    while (fu_devs[hs].parent >= 0 && fu_devs[fu_hub_dev(fu_devs[hs].parent)].speed != SPD_HS) hs = fu_hub_dev(fu_devs[hs].parent);
    if (fu_devs[hs].parent < 0) return 1;
    psl = (uint32_t)slot_of_dev(fu_hub_dev(fu_devs[hs].parent));
    pport = (uint32_t)fu_devs[hs].port;
    want_route = 0u;
    (void)want_route;
    if ((sl[s].sc[2] & 0xFFu) != psl || ((sl[s].sc[2] >> 8) & 0xFFu) != pport || (sl[s].sc[0] & SC_MTT) != 0u) return 0;
    if (psl == 0u || !(sl[psl].sc[0] & SC_HUB) || !sl[psl].hub_taken) return 0;
    if (((sl[psl].sc[1] >> 24) & 0xFFu) != (uint32_t)fu_hub_nports(fu_devs[fu_hub_dev(fu_devs[hs].parent)].hubi)) return 0;
    return 1;
}

/* ---- commands ------------------------------------------------------------------------------------------------------------ */
static void ctx_read(uint64_t pa, uint32_t *w, uint32_t n) { uint32_t i; for (i = 0u; i < n; i++) w[i] = d32(pa + 4u * i); }

static uint64_t out_ctx(int s) { return (uint64_t)d32(FU_PA + 8u * (uint32_t)s) | (uint64_t)d32(FU_PA + 8u * (uint32_t)s + 4u) << 32; }

static void out_write_slot(int s)
{
    uint64_t o = out_ctx(s);
    uint32_t i;
    if (o == 0u) { fu_vio("an Output Device Context pointer of 0 for slot %d", s); return; }
    for (i = 0u; i < 3u; i++) dw32(o + 4u * i, sl[s].sc[i]);
    dw32(o + 12u, (uint32_t)sl[s].state << 27 | (uint32_t)(fu_devs[sl[s].dev].addr & 0xFF));
}

static void out_write_ep(int s, int dci)
{
    uint64_t o = out_ctx(s) + 32u * (uint32_t)dci;
    fu_ep_t *e = &sl[s].ep[dci];
    dw32(o + 0u, (uint32_t)e->state | e->ival << 16);
    dw32(o + 4u, e->type << 3 | e->mps << 16 | 6u);
    dw32(o + 8u, ((uint32_t)e->deq & ~15u) | (uint32_t)(e->dcs ^ 1));   /* EP_CTX_BROKEN_DCS: the DCS written back inverted */
    dw32(o + 12u, (uint32_t)(e->deq >> 32));
}

/* N48: the second folded change on the root port, raised when the first removal's Stop Endpoint or Disable Slot arrives (so the
 * worker reads it while that removal is the running job) */
static void root_fold2(uint32_t s)
{
    if (SC->root_fold2_on_stop && root_fold_state == 2 && (int)s == root_fold_slot) {
        root_fold_state = 3;
        portsc[1] = (portsc[1] & ~PS_PED) | 1u | PS_CSC;
        ev_psc(1u);
    }
}

/* the interrupt endpoints' write-back (B9): EP State on every change; TR Dequeue the ring's position only on entering Halted (2) or
 * Stopped (3), else a value changing at every write-back, unrelated to progress [CONV] */
static void out_write_int(int s, int dci)
{
    uint64_t o = out_ctx(s) + (uint64_t)(SC->csz ? 64u : 32u) * (uint32_t)dci;
    fu_ep_t *e = &sl[s].ep[dci];

    if (out_ctx(s) == 0u) return;
    dw32(o + 0u, (uint32_t)e->state | e->ival << 16);
    dw32(o + 4u, e->type << 3 | e->mps << 16 | 6u);
    if (e->state == 2 || e->state == 3) {
        dw32(o + 8u, ((uint32_t)e->deq & ~15u) | (uint32_t)(e->dcs ^ 1));   /* EP_CTX_BROKEN_DCS: the DCS written back inverted */
        dw32(o + 12u, (uint32_t)(e->deq >> 32));
    } else {
        wb_ctr++;
        dw32(o + 8u, 0x0D000000u | (wb_ctr << 4));
        dw32(o + 12u, 0u);
    }
}

static void ep_set(int s, int dci, int st)
{
    if (sl[s].ep[dci].state == st) return;
    sl[s].ep[dci].state = st;
    if (dci >= 2) out_write_int(s, dci);
}

static void cmd_exec(const uint32_t t[4], uint64_t pa)
{
    uint32_t type = TRB_TYPE(t[3]), s = t[3] >> 24, dci = (t[3] >> 16) & 0x1Fu, icc[2], scx[4], ec[5], i, add;
    uint64_t ip = ((uint64_t)t[1] << 32 | t[0]) & ~15ull;
    int d;

    if (type == T_NOOP) { ev_cce(pa, CC_SUCCESS, 0u); return; }
    if (type == T_ENSLOT) {
        for (i = 1u; i <= 8u; i++) if (!sl[i].used) break;
        if (i > 8u) { ev_cce(pa, 9u, 0u); return; }
        memset(&sl[i], 0, sizeof sl[i]);
        sl[i].used = 1; sl[i].state = 1; sl[i].dev = -1;
        ev_cce(pa, CC_SUCCESS, i);
        return;
    }
    if (s == 0u || s > 8u || !sl[s].used) { fu_vio("a slot command (type %u) for slot %u before its Enable Slot completed", type, s); ev_cce(pa, 11u, s); return; }
    if (type == T_STOPEP || type == T_DISSLOT) root_fold2(s);
    if (type == T_DISSLOT) {
        for (i = 2u; i < 32u; i++) if (sl[s].ep[i].td_set && sl[s].ep[i].state == 1) fu_vio("Disable Slot with endpoint %u running a TD (slot %u)", i, s);
        d = sl[s].dev;
        if (d >= 0 && fu_devs[d].addr != 0) { fu_devs[d].addr = 0; fu_devs[d].cfg = 0; }
        sl[s].used = 0;
        ev_cce(pa, CC_SUCCESS, s);
        if (SC->late_ev) { late_slot = s; late_due = fu_t + FU_MS(2); }   /* N20: a Transfer Event naming the slot just disabled, 2 ms on */
        return;
    }
    if (type == T_ADDRDEV) {
        ctx_read(ip, icc, 2u);
        ctx_read(ip + 32u, scx, 4u);
        ctx_read(ip + 64u, ec, 5u);
        if ((icc[1] & 3u) != 3u) { ev_cce(pa, CC_PARAMETER, s); return; }
        d = dev_of_ctx(scx);
        if (d < 0 || !fu_devs[d].connected || !fu_devs[d].enabled || !fu_devs[d].at0) { ev_cce(pa, CC_TRANSACTION, s); return; }
        /* B2: the convention model - behind a HS hub (Parent Hub Slot ID != 0) LS takes 2, FS 1; a HS device 3 */
        if (fu_devs[d].speed != SPD_HS && (scx[2] & 0xFFu) != 0u) {
            uint32_t want = fu_devs[d].speed == SPD_LS ? 2u : 1u;
            if (SC->lsfs_refuse || ((scx[0] >> 20) & 0xFu) != want) { ev_cce(pa, CC_PARAMETER, s); return; }
        }
        if (fu_devs[d].speed == SPD_HS && ((scx[0] >> 20) & 0xFu) != 3u) { ev_cce(pa, CC_PARAMETER, s); return; }
        if (fu_devs[d].speed != SPD_HS && addr_fails_left > 0) { addr_fails_left--; ev_cce(pa, CC_TRANSACTION, s); return; }
        memcpy(sl[s].sc, scx, sizeof scx);
        sl[s].dev = d;
        if (!tt_path_ok((int)s)) { ev_cce(pa, CC_SPLIT, s); return; }
        fu_devs[d].addr = next_addr++;
        if (next_addr > 127) next_addr = 1;
        fu_devs[d].at0 = 0;
        sl[s].state = 2;
        sl[s].ep[1].state = 1;
        sl[s].ep[1].type = 4u;
        sl[s].ep[1].mps = ec[1] >> 16;
        sl[s].ep[1].deq = ((uint64_t)ec[3] << 32 | ec[2]) & ~15ull;
        sl[s].ep[1].dcs = (int)(ec[2] & 1u);
        out_write_slot((int)s);
        out_write_ep((int)s, 1);
        ev_cce(pa, CC_SUCCESS, s);
        return;
    }
    if (type == T_EVALCTX) {
        ctx_read(ip, icc, 2u);
        ctx_read(ip + 64u, ec, 5u);
        if (icc[1] & 2u) sl[s].ep[1].mps = ec[1] >> 16;
        ev_cce(pa, CC_SUCCESS, s);
        return;
    }
    if (type == T_CFGEP) {
        ctx_read(ip, icc, 2u);
        ctx_read(ip + 32u, scx, 4u);
        add = icc[1];
        d = sl[s].dev;
        if (d >= 0 && fu_devs[d].hubi >= 0 && SC->hub_cfg_fail && d == 0) { sl[s].cfg_failed = 1; ev_cce(pa, CC_PARAMETER, s); return; }
        if (sl[s].hub_taken && ((scx[0] & (SC_HUB | SC_MTT)) != (sl[s].sc[0] & (SC_HUB | SC_MTT)) || (scx[1] >> 24) != (sl[s].sc[1] >> 24)
                                || ((scx[2] >> 16) & 3u) != ((sl[s].sc[2] >> 16) & 3u))) {
            fu_vio("a hub-field change after configuration (slot %u)", s);
            ev_cce(pa, CC_PARAMETER, s);
            return;
        }
        if (!sl[s].hub_taken) {
            sl[s].sc[0] = (sl[s].sc[0] & ~(SC_HUB | SC_MTT | 0xF8000000u)) | (scx[0] & (SC_HUB | SC_MTT | 0xF8000000u));
            sl[s].sc[1] = (sl[s].sc[1] & 0x00FFFFFFu) | (scx[1] & 0xFF000000u);
            sl[s].sc[2] = (sl[s].sc[2] & ~0x30000u) | (scx[2] & 0x30000u);
            sl[s].hub_taken = 1;
            if (d >= 0 && fu_devs[d].hubi >= 0 && (scx[0] & SC_HUB) &&
                ((scx[1] >> 24) != (uint32_t)fu_hub_nports(fu_devs[d].hubi))) {
                fu_vio("the hub's Number of Ports differs from its descriptor (slot %u)", s);
            }
        }
        for (i = 2u; i < 32u; i++) {
            if (add & (1u << i)) {
                ctx_read(ip + 32u * (i + 1u), ec, 5u);
                sl[s].ep[i].type = (ec[1] >> 3) & 7u;
                sl[s].ep[i].mps = ec[1] >> 16;
                sl[s].ep[i].ival = (ec[0] >> 16) & 0xFFu;
                sl[s].ep[i].deq = ((uint64_t)ec[3] << 32 | ec[2]) & ~15ull;
                sl[s].ep[i].dcs = (int)(ec[2] & 1u);
                sl[s].ep[i].td_set = 0;
                ep_set((int)s, (int)i, 1);
                if (sl[s].ep[i].mps == 0u) fu_vio("an interrupt endpoint with MPS 0");
            }
        }
        sl[s].state = 3;
        out_write_slot((int)s);
        ev_cce(pa, CC_SUCCESS, s);
        return;
    }
    if (type == T_RESETEP) {
        if (sl[s].ep[dci].state != 2) { ev_cce(pa, CC_CTX_STATE, s); return; }
        ep_set((int)s, (int)dci, 3);
        sl[s].ep[dci].td_set = 0;
        if (sl[s].dev >= 0) fu_devs[sl[s].dev].host_reset[dci / 2u] = 1;
        ev_cce(pa, CC_SUCCESS, s);
        return;
    }
    if (type == T_STOPEP) {
        if (sl[s].ep[dci].td_set) { ev_xfer(sl[s].ep[dci].td, CC_STOPPED, 0u, s, dci); sl[s].ep[dci].td_set = 0; }
        if (sl[s].ep[dci].state == 1) ep_set((int)s, (int)dci, 3);
        ev_cce(pa, CC_SUCCESS, s);
        return;
    }
    if (type == T_SETTRDQ) {
        uint64_t q = ip;
        uint32_t c = t[0] & 1u, tt[4];
        if (sl[s].ep[dci].state != 3 && sl[s].ep[dci].state != 2) { ev_cce(pa, CC_CTX_STATE, s); return; }
        tt[3] = d32(q + 12u);
        if (TRB_TYPE(tt[3]) == T_LINK) fu_vio("AVOID_DQ_ON_LINK: a dequeue pointer on a Link TRB");
        if ((tt[3] & 1u) == c) fu_vio("a Set TR Dequeue DCS different from the ring's true cycle");
        sl[s].ep[dci].deq = q;
        sl[s].ep[dci].dcs = (int)c;
        sl[s].ep[dci].state = 0;                  /* re-written: Set TR Dequeue leaves it Stopped (3) with the new dequeue */
        ep_set((int)s, (int)dci, 3);
        ev_cce(pa, CC_SUCCESS, s);
        return;
    }
    ev_cce(pa, 5u, s);
}

static void cmd_doorbell(void)
{
    uint32_t t[4];
    uint64_t pa;
    int cyc;

    if (halted) { fu_vio("a doorbell before Run"); return; }
    for (;;) {
        pa = cr_deq;
        cyc = cr_rcs;
        if (!trb_at(&pa, &cyc, t)) { cr_deq = pa; cr_rcs = cyc; return; }
        cr_deq = trb_next(pa);
        cr_rcs = cyc;
        if (pend_cmd_set) fu_vio("two commands pending");
        if (SC->cmd_ignore_at_ms && fu_now_ms() >= (uint64_t)SC->cmd_ignore_at_ms && !(SC->abort_race && race_done++)) {   /* the race: once */
            memcpy(pend_cmd, t, 16);
            pend_cmd_pa = pa;
            pend_cmd_set = 1;
            crr = 1;
            return;
        }
        cmd_exec(t, pa);
    }
}

/* ---- transfers ------------------------------------------------------------------------------------------------------- */
static void td_control(int s, int dci)
{
    fu_ep_t *e = &sl[s].ep[dci];
    uint32_t st[4], dt[4], ss[4], len = 0u, wlen, got;
    uint64_t pa = e->deq, spa, dpa = 0u, sspa;
    int cyc = e->dcs, stall = 0, d = sl[s].dev, has_data, busy = 0, r, out_data = 0;
    uint8_t buf[4096];

    if (!trb_at(&pa, &cyc, st)) return;
    if (TRB_TYPE(st[3]) != T_SETUP) { fu_vio("a control TD not starting with a Setup TRB"); return; }
    spa = pa;
    pa = trb_next(pa);
    if (!trb_at(&pa, &cyc, dt)) { fu_vio("a partial control TD (no Status TRB)"); return; }
    has_data = TRB_TYPE(dt[3]) == T_DATA;
    memset(ss, 0, sizeof ss);
    if (has_data) {
        dpa = pa;
        out_data = !(dt[3] & TRB_DIR_IN);
        pa = trb_next(pa);
        if (!trb_at(&pa, &cyc, ss)) { fu_vio("a partial control TD (no Status TRB)"); return; }
    } else {
        memcpy(ss, dt, 16);
    }
    if (TRB_TYPE(ss[3]) != T_STATUS) { fu_vio("a control TD without its Status TRB"); return; }
    sspa = pa;
    e->deq = trb_next(pa);
    e->dcs = cyc;
    wlen = st[1] >> 16;
    {   /* R0573: the Transfer Type of the Setup TRB must agree with the Data stage: 0 none, 2 OUT, 3 IN (Table 6-26); an OUT Data stage is immediate data of 1..8 bytes (Tables 6-27 to 6-29) */
        uint32_t trt = (st[3] >> 16) & 3u;
        if (!has_data && trt != 0u) fu_vio("Setup TRT %u without a Data stage", trt);
        if (has_data && out_data && trt != 2u) fu_vio("an OUT Data stage under Setup TRT %u", trt);
        if (has_data && !out_data && trt != 3u) fu_vio("an IN Data stage under Setup TRT %u", trt);
        if (has_data && out_data && !(dt[3] & TRB_IDT)) fu_vio("an OUT Data stage without IDT (the fake models immediate data only)");
        if (has_data && out_data && ((dt[2] & 0x1FFFFu) != wlen || wlen < 1u || wlen > 8u)) fu_vio("an OUT Data stage whose length differs from wLength (or not 1..8)");
        if (has_data && out_data && (dt[3] & (TRB_IOC | 0x10u | TRB_ISP))) fu_vio("an OUT Data stage with IOC, ISP or Chain set");
        if (has_data && out_data && ((dt[2] >> 17) & 0x1Fu) != 0u) fu_vio("an OUT Data stage with a TD Size");
        if (!(ss[3] & TRB_IOC) && TRB_TYPE(ss[3]) == T_STATUS) fu_vio("a Status stage without IOC");
        if (TRB_TYPE(ss[3]) == T_STATUS && !!(ss[3] & TRB_DIR_IN) != !(has_data && !out_data)) fu_vio("a Status stage whose DIR is not opposite to the Data stage's");
    }
    if (d < 0 || !fu_devs[d].connected || !fu_devs[d].enabled) {
        e->state = 2;
        ev_xfer(spa, CC_TRANSACTION, 8u, (uint32_t)s, (uint32_t)dci);
        return;
    }
    if (sl[s].cfg_failed) fu_vio("a request to a hub after its failed Configure Endpoint");
    if (!tt_path_ok(s)) { e->state = 2; ev_xfer(spa, CC_SPLIT, 8u, (uint32_t)s, (uint32_t)dci); return; }
    if (fu_devs[d].speed != SPD_HS && !fu_hub_tt_ok(d, sl[s].sc, &busy)) {
        e->state = 2;
        ev_xfer(spa, CC_SPLIT, 8u, (uint32_t)s, (uint32_t)dci);
        return;
    }
    /* VLI_HUB_TT_QUIRK: a FS device on an internal-hub port, w50 < 0x0138C0, rung while MFINDEX & 7 == 0 -> Babble */
    if (SC->w50 != 0 && (uint32_t)SC->w50 < 0x000138C0u && fu_devs[d].speed == SPD_FS && fu_devs[d].parent == 0
        && ((fu_t / 6750u) & 7u) == 0u) {
        e->state = 2;
        ev_xfer(has_data ? dpa : spa, CC_BABBLE, 0u, (uint32_t)s, (uint32_t)dci);
        return;
    }
    {   /* R0573: a boot keyboard's class request (SET_IDLE, SET_PROTOCOL, SET_REPORT): the per-request answer of the scenario */
        fk_req_t q;
        int outcome = FK_OK, stage = 2;
        memset(&q, 0, sizeof q);
        q.rt = st[0] & 0xFFu; q.rq = (st[0] >> 8) & 0xFFu; q.wv = st[0] >> 16; q.wi = st[1] & 0xFFFFu; q.wl = wlen;
        q.data = out_data ? (int)(dt[0] & 0xFFu) : -1;
        memcpy(q.trb[0], st, 16); if (has_data) memcpy(q.trb[1], dt, 16); memcpy(q.trb[2], ss, 16);
        if (fk_dev_class(d, &q, &outcome, &stage)) {
            uint64_t fpa = stage == 1 ? dpa : sspa;
            int fdir = stage == 1 ? 0 : 1;      /* the failed stage's direction (USB 2.0 Table 11-18), written down here from the standard, not from the code under test:
                                                 * an OUT Data stage is OUT; the Status stage of an OUT request or of one with no Data stage is IN */
            if (outcome == FK_STALL || outcome == FK_ERR) {
                e->state = 2;
                if (fu_hub_tt_of(d) >= 0) fu_hub_tt_fail(d, st[0], fdir);
                ev_xfer(fpa, outcome == FK_STALL ? CC_STALL : CC_TRANSACTION, 0u, (uint32_t)s, (uint32_t)dci);
                return;
            }
            if (outcome == FK_SLOW) { e->td = sspa; e->td2 = sspa; e->td_set = 1; e->ctl_due = fu_t + FU_MS(fu_sc->kreq_delay_ms); e->ctl_trb = sspa; return; }
            if (outcome == FK_TIMEOUT) { e->td = fpa; e->td2 = fpa; e->td_set = 1; return; }
            ev_xfer(sspa, CC_SUCCESS, 0u, (uint32_t)s, (uint32_t)dci);
            return;
        }
    }
    len = sizeof buf;
    if (fu_devs[d].hubi >= 0) r = fu_hub_control(d, st[0], st[1], buf, &len, &stall);
    else r = fu_dev_control(d, st[0], st[1], buf, &len, &stall);
    if (r < 0) {                                       /* the TT failed the transaction at the IN data stage (N29) */
        e->state = 2;
        fu_hub_tt_fail(d, st[0], 1);
        ev_xfer(has_data ? dpa : spa, CC_TRANSACTION, wlen, (uint32_t)s, (uint32_t)dci);
        return;
    }
    if (r == 0) {                                      /* the device does not answer: the TD stays pending; a detach ends it with a
                                                        * Transaction Error (ctl_tick), else the worker's own bound */
        e->td = has_data ? dpa : spa;
        e->td2 = has_data ? dpa : sspa;              /* F1: the STALL names the Data or Status TRB */
        e->td_set = 1;
        return;
    }
    if (stall) {
        e->state = 2;
        ev_xfer(has_data ? dpa : sspa, CC_STALL, has_data ? wlen : 0u, (uint32_t)s, (uint32_t)dci);
        return;
    }
    got = len < wlen ? len : wlen;
    if (has_data) {
        dwbuf((uint64_t)dt[1] << 32 | dt[0], buf, got);
        if (got < wlen) ev_xfer(dpa, CC_SHORT, wlen - got, (uint32_t)s, (uint32_t)dci);
    }
    ev_xfer(sspa, CC_SUCCESS, 0u, (uint32_t)s, (uint32_t)dci);
}

static void td_int_arm(int s, int dci)
{
    fu_ep_t *e = &sl[s].ep[dci];
    uint32_t t[4];
    uint64_t pa = e->deq;
    int cyc = e->dcs;

    if (e->td_set) return;
    if (!trb_at(&pa, &cyc, t)) return;
    if (TRB_TYPE(t[3]) != T_NORMAL) { fu_vio("an interrupt TD that is not a Normal TRB"); return; }
    e->td = pa;
    e->td_set = 1;
    e->deq = trb_next(pa);
    e->dcs = cyc;
}

int fk_is_kbd_dev(int d);
static void int_deliver_now(int s, int dci);
static void db_write(uint32_t target_slot, uint32_t v)
{
    int s = (int)target_slot, dci = (int)(v & 0xFFu);

    if (s == 0) { cmd_doorbell(); return; }
    if (halted) { fu_vio("a doorbell before Run"); return; }
    if (s > 8 || !sl[s].used) { fu_vio("a doorbell to slot %d not enabled", s); return; }
    if (dci < 1 || sl[s].ep[dci].state == 0) { fu_vio("a doorbell to an endpoint not enabled (slot %d dci %d)", s, dci); return; }
    if (pend_cmd_set) { /* a command pending on it is allowed only for other slots; recorded loosely */ }
    if (sl[s].ep[dci].state == 2) return;            /* halted: the doorbell is ignored until the reset */
    ep_set(s, dci, 1);
    if (dci == 1) td_control(s, dci);
    else { td_int_arm(s, dci); int_deliver_now(s, dci); }
}

/* R0573: a keyboard with a report waiting answers the armed TD at once (the device had NAKed it and kept the report): the same delivery as ctl_tick's */
static void int_deliver_now(int s, int dci)
{
    fu_ep_t *e = &sl[s].ep[dci];
    int d = sl[s].dev, r;
    uint8_t buf[1024];
    uint32_t len = 0u, t2;
    uint64_t b;

    if (d < 0 || !fk_is_kbd_dev(d) || !e->td_set || e->state != 1 || !fu_devs[d].connected || !fu_devs[d].enabled) return;
    r = fu_dev_report(d, dci / 2, buf, e->mps, &len);
    if (r == 0) return;
    if (r == -2) { e->td_set = 0; ev_xfer(e->td, CC_MISSED, e->mps, (uint32_t)s, (uint32_t)dci); return; }   /* R0574 Gate 3 (Q46): counted only, the endpoint keeps running */
    if (r < 0) { ep_set(s, dci, 2); e->td_set = 0; ev_xfer(e->td, CC_TRANSACTION, e->mps, (uint32_t)s, (uint32_t)dci); return; }
    t2 = d32(e->td + 8u) & 0x1FFFFu;
    b = (uint64_t)d32(e->td + 4u) << 32 | d32(e->td);
    if (len > t2) len = t2;
    dwbuf_vis(b, buf, len);
    e->td_set = 0;
    ev_xfer(e->td, len < t2 ? CC_SHORT : CC_SUCCESS, t2 - len, (uint32_t)s, (uint32_t)dci);
}

/* every tick: interrupt reports, root-port resets, the abort, the hub and device models' timers */
static void ctl_tick(void)
{
    int s, dci, d;
    uint32_t len;
    uint8_t buf[1024];
    fu_ep_t *e;
    uint32_t p;

    if (late_slot != 0u && fu_t >= late_due) { ev_xfer(FU_PA, CC_SUCCESS, 0u, late_slot, 3u); late_slot = 0u; }
    for (p = 1u; p <= 5u; p++) {
        if (pr_end[p] != 0u && fu_t >= pr_end[p]) {
            pr_end[p] = 0u;
            portsc[p] = (portsc[p] & ~(PS_PR | PS_PLS_MASK | 0x3C00u)) | PS_PED | PS_PRC | ((uint32_t)(SC->root_speed ? SC->root_speed : 3) << 10);
            d = fu_dev_find(-1, (int)p);
            if (d >= 0) {
                fu_devs[d].enabled = 1; fu_devs[d].at0 = 1;
                /* a bus reset re-initialises the device's data toggles (USB 2.0 9.1.1.4), as the hub model's reset already did [Gate 3 on
                 * A2 fix, found by N44: a root-port device re-enumerated after F2's folded change kept its old toggles] */
                memset(fu_devs[d].toggle, 0, sizeof fu_devs[d].toggle);
                memset(fu_devs[d].host_reset, 0, sizeof fu_devs[d].host_reset);
                fu_devs[d].next_report_ms = 0;
            }
            ev_psc(p);
        }
    }
    for (s = 1; s <= 8; s++) {
        if (!sl[s].used || sl[s].dev < 0) continue;
        e = &sl[s].ep[1];
        if (e->td_set && e->ctl_due != 0u && fu_t >= e->ctl_due && fu_devs[sl[s].dev].connected && fu_devs[sl[s].dev].enabled) {
            e->ctl_due = 0u; e->td_set = 0;                      /* R0573: the slow request answers */
            ev_xfer(e->ctl_trb, CC_SUCCESS, 0u, (uint32_t)s, 1u);
        }
        if (e->td_set && (!fu_devs[sl[s].dev].connected || !fu_devs[sl[s].dev].enabled)) {
            e->td_set = 0;
            e->ctl_due = 0u;
            e->state = 2;
            if (fu_hub_tt_of(sl[s].dev) >= 0) ev_xfer(e->td2, CC_STALL, 0u, (uint32_t)s, 1u);   /* F1 */
            else ev_xfer(e->td, CC_TRANSACTION, 0u, (uint32_t)s, 1u);
        }
        for (dci = 2; dci < 32; dci++) {
            e = &sl[s].ep[dci];
            if (!e->td_set || e->state != 1) continue;
            d = sl[s].dev;
            if (SC->fs_periodic_dead && fu_devs[d].speed == SPD_FS && fu_hub_tt_of(d) >= 0) continue;   /* F5 */
            if (!fu_devs[d].connected || !fu_devs[d].enabled) {
                if (fu_t >= e->td_due) {
                    ep_set(s, dci, 2); e->td_set = 0;
                    ev_xfer(e->td, fu_hub_tt_of(d) >= 0 ? CC_SPLIT : CC_TRANSACTION, e->mps, (uint32_t)s, (uint32_t)dci);   /* F3 */
                }
                continue;
            }
            len = 0u;
            if (SC->int_err_idx && fu_devs[d].hubi < 0 && ((e->td - FU_PA) & 4095u) / 16u == (uint64_t)SC->int_err_idx && !int_err_done[s][dci]) {
                int_err_done[s][dci] = 1;            /* K14: the TD before the Link fails; the reset's Set TR Dequeue must not name the Link */
                ep_set(s, dci, 2); e->td_set = 0; ev_xfer(e->td, CC_TRANSACTION, e->mps, (uint32_t)s, (uint32_t)dci);
                continue;
            }
            if (fu_devs[d].hubi >= 0) {
                if (!fu_hub_bitmap(d, buf, &len)) continue;
            } else {
                int r = fu_dev_report(d, dci / 2, buf, e->mps, &len);
                if (r == 0) continue;
                if (r == -2) { e->td_set = 0; ev_xfer(e->td, CC_MISSED, e->mps, (uint32_t)s, (uint32_t)dci); continue; }   /* R0574 Gate 3 (Q46): counted only, the endpoint keeps running */
                if (r < 0) { ep_set(s, dci, 2); e->td_set = 0; ev_xfer(e->td, CC_TRANSACTION, e->mps, (uint32_t)s, (uint32_t)dci); continue; }
            }
            {
                uint32_t t2 = d32(e->td + 8u) & 0x1FFFFu;
                uint64_t b = (uint64_t)d32(e->td + 4u) << 32 | d32(e->td);
                if (len > t2) len = t2;
                dwbuf_vis(b, buf, len);
                e->td_set = 0;
                ev_xfer(e->td, len < t2 ? CC_SHORT : CC_SUCCESS, t2 - len, (uint32_t)s, (uint32_t)dci);
            }
        }
    }
    if (abort_pending) {
        if (SC->abort_race && pend_cmd_set) {             /* the command's own Success completion after CA (N2-6) */
            pend_cmd_set = 0;
            cmd_exec(pend_cmd, pend_cmd_pa);
        } else if (pend_cmd_set) {
            pend_cmd_set = 0;
            ev_cce(pend_cmd_pa, CC_CMD_STOPPED, 0u);        /* it never executed (the p.94 note) */
        }
        if (!SC->crr_stuck) crr = 0;
        abort_pending = 0;
    }
    if (SC->hse_at_ms && fu_now_ms() >= (uint64_t)SC->hse_at_ms) usbsts |= STS_HSE;
    {   /* Gate 3's second batch: the timed root-port mechanisms */
        static int done_ss, done_erf, done_hd, done_hr;
        uint64_t ms = fu_now_ms();
        if (ms < 50u) { done_ss = done_erf = done_hd = done_hr = 0; }
        if (SC->root_fold_at_ms && root_fold_state == 0 && ms >= (uint64_t)SC->root_fold_at_ms && fu_devs[0].connected) {
            root_fold_state = 1;                                          /* F2, root-port form: departs, PORTSC unchanged meanwhile */
            root_fold_back = ms + (uint64_t)SC->root_fold_ms;
            root_fold_slot = slot_of_dev(0);
            fu_devs[0].connected = 0; fu_devs[0].enabled = 0; fu_devs[0].at0 = 0; fu_devs[0].addr = 0; fu_devs[0].cfg = 0;
        }
        if (root_fold_state == 1 && ms >= root_fold_back) {               /* back: CCS 1, PED 0, CSC 1, one Port Status Change Event */
            root_fold_state = 2;
            fu_devs[0].connected = 1;
            portsc[1] = (portsc[1] & ~PS_PED) | 1u | PS_CSC;
            ev_psc(1u);
        }
        if (SC->ss_ms && !done_ss && ms >= (uint64_t)SC->ss_ms) {          /* N22: a USB 3 root port connects */
            done_ss = 1; portsc[2] |= 1u | PS_CSC; ev_psc(2u);
        }
        if (SC->erf_burst_ms && !done_erf && ms >= (uint64_t)SC->erf_burst_ms) {   /* N18: 140 events between two polls */
            int k;
            done_erf = 1;
            for (k = 0; k < 140; k++) ev_psc(3u);
        }
        if (SC->hub_detach_ms && !done_hd && ms >= (uint64_t)SC->hub_detach_ms) {  /* N21: the internal hub leaves root port 1 */
            done_hd = 1;
            fu_hub_detach(0);
            portsc[1] = (portsc[1] & ~(1u | PS_PED | 0x3C00u)) | PS_CSC | PS_PP;
            ev_psc(1u);
        }
        if (SC->hub_reattach_ms && done_hd && !done_hr && ms >= (uint64_t)SC->hub_reattach_ms) {   /* and returns */
            done_hr = 1;
            fu_devs[0].connected = 1;
            portsc[1] = (portsc[1] & ~0x3C00u) | 1u | PS_CSC | PS_PP;
            ev_psc(1u);
        }
    }
}

/* ---- MMIO -------------------------------------------------------------------------------------------------------------- */
uint32_t usbh_hw_rd32(uint64_t pa)
{
    uint32_t off, v, p;

    if (pa < FU_XB || pa + 4u > FU_XB + FU_BAR || (pa & 3u) != 0u) { usbh_state.guard = 1u; return ONES; }
    if (usbh_state.cells != NULL && usbh_state.cells->ctl.start != 1u) fu_vio("a worker access to XB with start = 2");
    off = (uint32_t)(pa - FU_XB);
    g_mmio_reads++;
    if (in_reset && fu_t >= reset_end && !SC->hcrst_stuck) { in_reset = 0; usbcmd &= ~CMD_HCRST; cnr = SC->cnr_stuck ? 1 : 0; }
    if (SC->ones_after_ms && fu_now_ms() >= (uint64_t)SC->ones_after_ms) return ONES;
    if (off < OPB || (off >= XECP_B && off < RTB)) return cap_reg(off);   /* [Gate 3 fix: was `off >= XECP_B`, which sent the runtime
                                                                            * registers (0x600: MFINDEX, IMAN, ERDP) to the capability
                                                                            * model, so MFINDEX read 0 and the TT quirk's wait never ended
                                                                            * before its bound: a test-authoring bug, found in N8] */
    if (off == OPB + XO_USBCMD) return usbcmd;
    if (off == OPB + XO_USBSTS) {
        v = (halted ? STS_HCH : 0u) | (cnr ? STS_CNR : 0u) | (usbsts & STS_HSE);
        return v;
    }
    if (off == OPB + XO_PAGESIZE) return SC->pagesize_bad ? 2u : 1u;
    if (off == OPB + XO_CRCR_LO) return crr ? CRCR_CRR : 0u;
    if (off == OPB + XO_CONFIG) return config;
    if (off >= OPB + XO_PORTSC && off < OPB + XO_PORTSC + 5u * 16u && (off & 0xFu) == 0u) {
        p = (off - (OPB + XO_PORTSC)) / 16u + 1u;
        return portsc[p];
    }
    if (off == RTB + XR_MFINDEX) return (uint32_t)(fu_t / 6750u) & 0x3FFFu;   /* 125 us at 54 MHz */
    if (off == IRB + XI_IMAN) return iman;
    if (off == IRB + XI_ERDP_LO) return erdp_lo;
    return 0u;
}

static void port_write(uint32_t p, uint32_t w)
{
    uint32_t cur = portsc[p];
    int d;

    if ((w & PS_PRESERVE) != (cur & PS_PRESERVE) && !((w & PS_PP) && !(cur & PS_PP))) fu_vio("a PORTSC write that changes the RWS fields (port %u)", p);
    if ((w & PS_PED) && (w & (PS_CHANGES | PS_PR))) fu_vio("a PORTSC write that clears a change bit or PED the worker did not intend (port %u)", p);
    if ((w & PS_CHANGES) & ~cur) { /* clearing a clear bit: harmless */ }
    portsc[p] &= ~(w & PS_CHANGES);
    if (w & PS_PP) portsc[p] |= PS_PP;
    if ((w & PS_PP) && !(cur & PS_PP)) {             /* N7: the port powered: with PPC = 0 a violation; a device present connects */
        if (!SC->ppc) fu_vio("a PP write with PPC = 0 (port %u)", p);
        d = fu_dev_find(-1, (int)p);
        if (d >= 0 && fu_devs[d].connected) { portsc[p] |= 1u | PS_CSC; ev_psc(p); }
    }
    if ((w & PS_PED) && (cur & PS_PED)) {
        if (!SC->ped_stuck) portsc[p] &= ~PS_PED;
        d = fu_dev_find(-1, (int)p);
        if (d >= 0 && !SC->ped_stuck) { fu_devs[d].enabled = 0; fu_devs[d].at0 = 0; }
    }
    if (w & PS_PR) {
        portsc[p] |= PS_PR;
        portsc[p] &= ~PS_PED;
        pr_end[p] = fu_t + FU_MS(10);
        d = fu_dev_find(-1, (int)p);
        if (d >= 0) fu_devs[d].enabled = 0;
    }
}

void usbh_hw_wr32(uint64_t pa, uint32_t v)
{
    uint32_t off, p;

    if (pa < FU_XB || pa + 4u > FU_XB + FU_BAR || (pa & 3u) != 0u) { usbh_state.guard = 1u; return; }
    if (usbh_state.cells != NULL && usbh_state.cells->ctl.start != 1u) fu_vio("a worker access to XB with start = 2");
    off = (uint32_t)(pa - FU_XB);
    if (off >= OPB && off < RTB && (cnr || in_reset) && off != OPB + XO_USBSTS && !(off == OPB + XO_USBCMD && (v & CMD_HCRST) == 0u && in_reset)) {
        fu_vio("an Operational write before CNR = 0 or while HCRST = 1 (0x%x)", off);
    }
    if (off == OPB + XO_USBCMD) {
        if ((v & CMD_HCRST) && !halted) fu_vio("HCRST with HCH = 0");
        if (v & (CMD_INTE | CMD_HSEE)) fu_vio("USBCMD written with INTE or HSEE");
        if (v & CMD_HCRST) {
            in_reset = 1; cnr = 1; reset_end = fu_t + FU_MS(2);
            usbcmd = CMD_HCRST;
            memset(portsc, 0, sizeof portsc);
            return;
        }
        usbcmd = v;
        if ((v & CMD_RS) && halted) {
            if (!SC->run_stuck) halted = 0;
            ran = 1;
            /* S1b L22, L19 [OBS]: port 1 after Run, without a port reset: CCS 1, PED 0, PLS 7, PP 1, CSC 1; one PSC event */
            if (fu_dev_find(-1, 1) >= 0 && fu_devs[fu_dev_find(-1, 1)].connected) {
                portsc[1] = SC->pp0 ? (0x400202E1u & ~PS_PP & ~1u & ~PS_CSC) : 0x400202E1u;
                if (!SC->pp0) ev_psc(1u);
            } else {
                portsc[1] = SC->pp0 ? 0u : PS_PP;
            }
            for (p = 2u; p <= 5u; p++) portsc[p] = PS_PP;
        }
        if (!(v & CMD_RS) && !SC->hch_stuck) halted = 1;
        return;
    }
    if (off == OPB + XO_CONFIG) { config = v; return; }
    if (off == OPB + XO_CRCR_LO) {
        if (v & CRCR_CA) { abort_pending = 1; cmd_abort_t = fu_t; return; }
        crcr_lo = v; cr_deq = FU_PA + 0u; cr_deq = (uint64_t)(v & ~63u); cr_rcs = (int)(v & 1u);
        return;
    }
    if (off == OPB + XO_CRCR_HI) { if (!abort_pending) cr_deq |= (uint64_t)v << 32; return; }
    if (off == OPB + XO_DCBAAP_LO) { dcbaap_lo = v; return; }
    if (off == OPB + XO_DCBAAP_HI) { dcbaap_hi = v; return; }
    if (off >= OPB + XO_PORTSC && off < OPB + XO_PORTSC + 5u * 16u && (off & 0xFu) == 0u) {
        port_write((off - (OPB + XO_PORTSC)) / 16u + 1u, v);
        return;
    }
    if (off == IRB + XI_IMAN) { if (v & IMAN_IE) fu_vio("IMAN.IE set"); iman = v & ~1u; return; }
    if (off == IRB + XI_ERSTSZ) { erstsz = v; return; }
    if (off == IRB + XI_ERSTBA_LO) {
        uint64_t e;
        if (!halted) fu_vio("ERSTBA written with HCH = 0");
        erstba_lo = v;
        e = FU_PA + 0u;
        e = (uint64_t)v;
        er_base = (uint64_t)d32(e) | (uint64_t)d32(e + 4u) << 32;
        er_size = d32(e + 8u) & 0xFFFFu;
        er_ok = (erstsz == 1u) && er_size >= 16u && er_size <= 4096u;
        er_enq = 0u; er_deq = 0u; er_pcs = 1;
        if (SC->mem_bad) dw32(e + 8u, 64u);
        return;
    }
    if (off == IRB + XI_ERSTBA_HI) return;
    if (off == IRB + XI_ERDP_LO) {
        uint64_t now = ((uint64_t)erdp_hi << 32) | v;
        if (erdp_prev_set && (now & ~15ull) == (erdp_prev & ~15ull) && ran && er_ok) fu_vio("two equal ERDP writes in a row (p.166)");
        erdp_prev = now; erdp_prev_set = 1;
        erdp_lo = v;
        if (er_ok) { er_deq = (uint32_t)(((now & ~15ull) - er_base) / 16u) % er_size; ev_flush(); }
        return;
    }
    if (off == IRB + XI_ERDP_HI) { erdp_hi = v; return; }
    if (off >= DBB && off < DBB + 4u * 256u) { db_write((off - DBB) / 4u, v); return; }
}

/* ---- the harness ---------------------------------------------------------------------------------------------------------- */
static usb_cells_t cells;
void (*fk_hook)(uint64_t ms);
void (*fk_prestart)(usb_cells_t *c);
usb_cells_t *fk_cells(void) { return &cells; }
int fk_dev_class(int d, fk_req_t *q, int *outcome, int *stage);

static void drain(char *out, size_t cap, size_t *n)
{
    char line[256];
    uint32_t h = cells.logw.head, t = cells.logr.tail, k;

    while (t != h) {
        k = usb0_format_rec(&cells.logw.rec[t % USB_LOG_N], line, sizeof line);
        if (*n + k + 1u < cap) { memcpy(out + *n, line, k + 1u); *n += k; }
        t++;
    }
    cells.logr.tail = t;
}

void fu_run(const fu_scenario_t *sc, char *out, size_t cap)
{
    size_t n = 0u;
    uint64_t end, next_drain;
    uint32_t r;
    int planted = 0;

    SC = sc;
    fu_sc = sc;
    fu_cnt_off = sc->cnt_off;
    g_idle_mmio = 0u;
    fu_dev_reset_once();
    memset(vio_buf, 0, sizeof vio_buf); vio_n = 0u;
    memset(&usbh_state, 0, sizeof usbh_state);
    memset((void *)usbh_dma, 0x5A, DMA);              /* garbage the worker must overwrite */
    memcpy(g_shadow, (const void *)usbh_dma, DMA);
    memset(g_dram, 0, DMA);
    memset(g_cw, 0, sizeof g_cw); memset(g_inv, 0, sizeof g_inv); g_step = 0u;
    memset(sl, 0, sizeof sl);
    memset(&cells, 0, sizeof cells);
    usbcmd = 0u; usbsts = 0u; config = 0u; crcr_lo = 0u; iman = 0u; erstsz = 0u; erdp_lo = erdp_hi = 0u;
    halted = !sc->hch0; cnr = 1; in_reset = 0; ran = 0; crr = 0; abort_pending = 0; abort_at_set = 0;
    reset_end = 0u; cr_deq = 0u; cr_rcs = 1; er_ok = 0; nback = 0; pend_cmd_set = 0; next_addr = 1;
    erdp_prev_set = 0; addr_fails_left = sc->addr_fail; torn_armed = 0; race_done = 0; late_slot = 0u; memset(int_err_done, 0, sizeof int_err_done);
    wb_ctr = 0u; root_fold_state = 0; root_fold_back = 0u; root_fold_slot = 0; fu_dev_reset_counts();
    memset(portsc, 0, sizeof portsc); memset(pr_end, 0, sizeof pr_end);
    g_mmio_reads = 0u;
    fu_t = 1000u;
    cnr = 0;                                          /* CNR clears within a few ms of the notify (the fake: at once) */
    if (sc->cnr_stuck) cnr = 1;
    fu_hub_reset_models(sc);
    cells.ctl.w50 = sc->w50 ? (uint32_t)sc->w50 : 0x000138C0u;
    cells.ctl.form = 1u;
    fk_reset();
    if (fk_prestart != NULL) fk_prestart(&cells);   /* R0573: core 0's tables, before ctl.start (KB-10.1) */
    cells.ctl.xhci_cpu_base = FU_XB;
    cells.ctl.bar_size = FU_BAR;
    cells.ctl.start = sc->start2 ? 2u : 1u;
    end = fu_t + FU_MS(sc->run_ms ? sc->run_ms : 8000);
    next_drain = fu_t + FU_MS(100);
    while (fu_t < end) {
        uint64_t m0 = g_mmio_reads; uint32_t e0 = usbh_state.events;
        fu_t += sc->wake_ticks ? (uint64_t)sc->wake_ticks : FU_WAKE;
        fu_hub_tick();
        fu_dev_tick();
        ctl_tick();
        if (sc->plant_guard_ms && !planted && fu_now_ms() >= (uint64_t)sc->plant_guard_ms) {
            static volatile uint32_t outside[16];
            usbh_hw_clean(outside, 64u);              /* N24: a maintenance call outside usbh_dma */
            planted = 1;
        }
        if (fk_hook != NULL) fk_hook(fu_now_ms());
        g_step++;
        r = usbh_worker_step(&cells);
        if (usbh_state.events == e0 && fu_now_ms() >= 4000u && usbh_state.phase == USB_ST_RUN) g_idle_mmio += g_mmio_reads - m0;
        if (sc->torn && ran && torn_armed == 0 && fu_now_ms() > 500u && fu_now_ms() < 520u) torn_armed = 1;
        if (!sc->no_drain && fu_t >= next_drain) { drain(out, cap, &n); next_drain = fu_t + FU_MS(100); }
        if (r == 1u && sc->start2) break;
    }
    drain(out, cap, &n);
    out[n] = '\0';
    g_polls_per_s = (uint64_t)usbh_state.polls * 1000u / (uint64_t)(sc->run_ms ? sc->run_ms : 8000);
}
uint64_t fu_idle_mmio(void) { return g_idle_mmio; }
int fu_torn_done(void) { return torn_armed == 3; }
uint64_t fu_polls_per_s(void) { return g_polls_per_s; }

uint64_t fu_mmio_reads(void) { return g_mmio_reads; }
