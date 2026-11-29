/*
 * usb_xhci.c - R0568 (ADR-0090 D6, D7, D13; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment A1 RATIFIED
 * 2026-11-24; Amendment A2 RATIFIED 2026-11-25 (the slot's eight pages, A2.3; rule 1 at the root ports, A2.1); spec revision 6, 4.1, 5.1, 6.2-6.4, 6.12): core 3's xHCI host - the DMA block, the seam's board half, the start W0-W14
 * (W5's PSI selection by A1.3, his N-9 b and the C-7 fix (a)), the rings, commands and the event pass, the once-a-second USBSTS and
 * DEAD. Model in force: Opus 5.5. Built only with AMINDS_USB_HOST, -fno-lto -mno-outline-atomics -fno-jump-tables
 * -fno-tree-switch-conversion (spec 2). The rule set U1-U12 (ADR-0090 D4) binds this unit: see usb_host.h.
 * The CPU-milestone documentation conventions do not apply (no 68000 instruction, CCR, fallible-operation count, A7 aliasing or PC
 * advancement is added: R0568 touches no machine state).
 */
#include <stdint.h>
#include <stddef.h>
#include "usb_host.h"
#include "usb_host_hw.h"
#include "usb_cells.h"

volatile uint32_t usbh_dma[USBH_PAGES * USBH_PAGE / 4u] __attribute__((aligned(65536)));

#define S usbh_state

/* ---- the seam's board half (spec 5.1): the two MMIO accessors and the two maintenance helpers, each noinline and guarded ------- */
#ifndef USBH_HOST_FAKE
static int usbh_in_dma(const volatile void *p, uint32_t n)
{
    uintptr_t a = (uintptr_t)p, b = (uintptr_t)&usbh_dma[0];

    return a >= b && a + n <= b + (uintptr_t)USBH_DMA_BYTES && a + n >= a;
}

__attribute__((noinline)) uint32_t usbh_hw_rd32(uint64_t pa)
{
    if (pa < S.xb || pa + 4u > S.xb_end || (pa & 3u) != 0u) {
        S.guard = 1u;
        return 0xFFFFFFFFu;
    }
    return *(volatile uint32_t *)(uintptr_t)pa;
}

__attribute__((noinline)) void usbh_hw_wr32(uint64_t pa, uint32_t v)
{
    if (pa < S.xb || pa + 4u > S.xb_end || (pa & 3u) != 0u) {
        S.guard = 1u;
        return;
    }
    *(volatile uint32_t *)(uintptr_t)pa = v;
}

__attribute__((noinline)) void usbh_hw_clean(const volatile void *p, uint32_t n)
{
    uintptr_t a, e;

    if (!usbh_in_dma(p, n)) {
        S.guard = 1u;
        return;
    }
    a = (uintptr_t)p & ~(uintptr_t)(USBH_LINE - 1u);
    e = (uintptr_t)p + n;
    __asm__ volatile("dsb sy" ::: "memory");
    for (; a < e; a += USBH_LINE) {
        __asm__ volatile("dc cvac, %0" :: "r"(a) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}

__attribute__((noinline)) void usbh_hw_civac(const volatile void *p, uint32_t n)
{
    uintptr_t a, e;

    if (!usbh_in_dma(p, n)) {
        S.guard = 1u;
        return;
    }
    a = (uintptr_t)p & ~(uintptr_t)(USBH_LINE - 1u);
    e = (uintptr_t)p + n;
    __asm__ volatile("dsb sy" ::: "memory");
    for (; a < e; a += USBH_LINE) {
        __asm__ volatile("dc civac, %0" :: "r"(a) : "memory");
    }
    __asm__ volatile("dsb sy" ::: "memory");
}
#endif

/* ---- pages and MMIO helpers ---------------------------------------------------------------------------------------------- */
volatile uint32_t *usbh_pg(uint32_t pg)
{
    return &usbh_dma[pg * USBH_PW];
}

uint64_t usbh_pg_pa(uint32_t pg)
{
    return usbh_hw_pa(usbh_pg(pg));
}

void usbh_zero_pages(uint32_t pg, uint32_t n)
{
    volatile uint32_t *p = usbh_pg(pg);
    uint32_t i;

    usbh_hw_civac(p, n * USBH_PAGE);                  /* the controller's last writes taken first: no dirty line over them */
    for (i = 0u; i < n * USBH_PW; i++) {
        p[i] = 0u;
    }
    usbh_hw_civac(p, n * USBH_PAGE);
}

uint32_t usbh_rd(uint64_t off)
{
    uint32_t v = usbh_hw_rd32(S.xb + off);

    if (S.guard != 0u) {
        usbh_dead(USBH_WHY_GUARD);
    }
    return v;
}

void usbh_wr(uint64_t off, uint32_t v)
{
    usbh_hw_wr32(S.xb + off, v);
    if (S.guard != 0u) {
        usbh_dead(USBH_WHY_GUARD);
    }
}

static void usbh_wr64(uint64_t off, uint64_t v)    /* 64-bit registers: two 32-bit accesses, low dword first (p.337) */
{
    usbh_wr(off, (uint32_t)v);
    usbh_wr(off + 4u, (uint32_t)(v >> 32));
}

/* an in-step bounded poll (spec 6: W1-W4, W11 and DEAD only): 1 met, 0 bound reached; an all-ones read never meets */
static int usbh_poll(uint64_t off, uint32_t mask, uint32_t want, uint32_t bound_ms, uint32_t *v)
{
    uint64_t t0 = usbh_hw_now(), next = t0, lim = usbh_ms(bound_ms), step = usbh_ms(1u), t;

    for (;;) {
        t = usbh_hw_now();
        if (t >= next) {
            *v = usbh_rd(off);
            if (*v != 0xFFFFFFFFu && (*v & mask) == want) {
                return 1;
            }
            if (t - t0 >= lim || S.guard != 0u) {
                return 0;
            }
            next = t + step;
        }
    }
}

/* ---- the encoders (T-ENC-U: each against the spec's hand-derived literal) -------------------------------------------------- */
void usbh_trb_setup(uint32_t t[4], uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen, uint32_t cyc)
{
    t[0] = (bmrt & 0xFFu) | (breq & 0xFFu) << 8 | (wval & 0xFFFFu) << 16;
    t[1] = (widx & 0xFFFFu) | (wlen & 0xFFFFu) << 16;
    t[2] = 8u;                                                   /* TRB Transfer Length 8 (Table 6-26, p.431; corrected from p.441 by R0573, KB-19.2) */
    t[3] = (cyc & 1u) | TRB_IDT | T_SETUP << TRB_TYPE_SHIFT | (wlen != 0u ? TRB_TRT_IN : TRB_TRT_NONE) << TRB_TRT_SHIFT;
}

void usbh_trb_data(uint32_t t[4], uint64_t pa, uint32_t len, uint32_t cyc)
{
    t[0] = (uint32_t)pa;
    t[1] = (uint32_t)(pa >> 32);
    t[2] = len & 0x1FFFFu;
    t[3] = (cyc & 1u) | TRB_ISP | T_DATA << TRB_TYPE_SHIFT | TRB_DIR_IN;
}

void usbh_trb_status(uint32_t t[4], int data_in, uint32_t cyc)  /* DIR = 0 after an IN data stage, 1 with none (p.73-74) */
{
    t[0] = 0u;
    t[1] = 0u;
    t[2] = 0u;
    t[3] = (cyc & 1u) | TRB_IOC | T_STATUS << TRB_TYPE_SHIFT | (data_in ? 0u : TRB_DIR_IN);
}

#ifdef AM_CORES_USB_KBD
/* R0573 (KB-7.6; ADR-0093 D9): the Setup Stage of a control request WITH an OUT data stage: as usbh_trb_setup, except the Transfer Type is 2
 * (OUT Data Stage, Table 6-26 bits 17:16, p.432) when wlen != 0 and 0 when wlen == 0. The existing encoder is not changed. */
void usbh_trb_setup_out(uint32_t t[4], uint32_t bmrt, uint32_t breq, uint32_t wval, uint32_t widx, uint32_t wlen, uint32_t cyc)
{
    t[0] = (bmrt & 0xFFu) | (breq & 0xFFu) << 8 | (wval & 0xFFFFu) << 16;
    t[1] = (widx & 0xFFFFu) | (wlen & 0xFFFFu) << 16;
    t[2] = 8u;
    t[3] = (cyc & 1u) | TRB_IDT | T_SETUP << TRB_TYPE_SHIFT | (wlen != 0u ? TRB_TRT_OUT : TRB_TRT_NONE) << TRB_TRT_SHIFT;
}

/* the immediate-data Data Stage TRB (Tables 6-27 to 6-29, p.432-434): DIR 0 (OUT), IDT 1 (the TRB holds the data, bytes 0..7 in dwords 0-1),
 * Length len (1..8), TD Size 0, no ISP, no IOC, no chain */
void usbh_trb_data_imm(uint32_t t[4], const uint8_t *data8, uint32_t len, uint32_t cyc)
{
    uint32_t i, lo = 0u, hi = 0u;

    for (i = 0u; i < len && i < 8u; i++) {
        if (i < 4u) {
            lo |= (uint32_t)data8[i] << (8u * i);
        } else {
            hi |= (uint32_t)data8[i] << (8u * (i - 4u));
        }
    }
    t[0] = lo;
    t[1] = hi;
    t[2] = len & 0x1FFFFu;
    t[3] = (cyc & 1u) | TRB_IDT | T_DATA << TRB_TYPE_SHIFT;
}
#endif

void usbh_trb_link(uint32_t t[4], uint64_t pa, uint32_t cyc)
{
    t[0] = (uint32_t)pa;
    t[1] = (uint32_t)(pa >> 32);
    t[2] = 0u;
    t[3] = (cyc & 1u) | TRB_TC | T_LINK << TRB_TYPE_SHIFT;
}

void usbh_trb_normal(uint32_t t[4], uint64_t pa, uint32_t len, uint32_t cyc)
{
    t[0] = (uint32_t)pa;
    t[1] = (uint32_t)(pa >> 32);
    t[2] = len & 0x1FFFFu;
    t[3] = (cyc & 1u) | TRB_ISP | TRB_IOC | T_NORMAL << TRB_TYPE_SHIFT;
}

/* a command TRB: type; a context or dequeue pointer; the Slot ID 31:24, the Endpoint ID 20:16 (or Enable Slot's Slot Type 20:16) */
void usbh_trb_cmd(uint32_t t[4], uint32_t type, uint64_t pa, uint32_t slot, uint32_t ep, uint32_t extra, uint32_t cyc)
{
    t[0] = (uint32_t)pa;
    t[1] = (uint32_t)(pa >> 32);
    t[2] = 0u;
    t[3] = (cyc & 1u) | (type & 0x3Fu) << TRB_TYPE_SHIFT | (slot & 0xFFu) << TRB_SLOT_SHIFT | (ep & 0x1Fu) << TRB_EP_SHIFT | extra;
}

uint32_t usbh_slot_dw0(uint32_t route, uint32_t speed, uint32_t hub, uint32_t mtt, uint32_t entries)
{
    return (route & SC_ROUTE_MASK) | (speed & 0xFu) << SC_SPEED_SHIFT | (mtt ? SC_MTT : 0u) | (hub ? SC_HUB : 0u)
           | (entries & 0x1Fu) << SC_ENTRIES_SHIFT;
}

uint32_t usbh_slot_dw1(uint32_t root, uint32_t nports)
{
    return (root & 0xFFu) << SC_ROOT_SHIFT | (nports & 0xFFu) << SC_NPORTS_SHIFT;
}

uint32_t usbh_slot_dw2(uint32_t ptt_slot, uint32_t ptt_port, uint32_t ttt)   /* Interrupter Target 0 */
{
    return (ptt_slot & 0xFFu) | (ptt_port & 0xFFu) << SC_PPORT_SHIFT | (ttt & 3u) << SC_TTT_SHIFT;
}

void usbh_ep_ctx(uint32_t e[5], uint32_t type, uint32_t mps, uint32_t interval, uint64_t deq, uint32_t dcs, uint32_t avg)
{
    e[0] = (interval & 0xFFu) << EC_INTERVAL_SHIFT;
    e[1] = EC_CERR_NORMAL << EC_CERR_SHIFT | (type & 7u) << EC_TYPE_SHIFT | (mps & 0xFFFFu) << EC_MPS_SHIFT;
    e[2] = ((uint32_t)deq & 0xFFFFFFF0u) | (dcs & EC_DCS);
    e[3] = (uint32_t)(deq >> 32);
    e[4] = (avg & 0xFFFFu) | (type == EP_TYPE_INT_IN ? (mps & 0xFFFFu) << 16 : 0u);   /* Max ESIT Payload Lo = MPS x 1 (p.236) */
}

/* ClearTTBuffer's wValue (Table 11-18, p.452): endpoint number 3:0, device address 10:4, type 12:11, 14:13 zero, direction 15 */
uint32_t usbh_ctt_wvalue(uint32_t ep, uint32_t addr, uint32_t type, uint32_t dir_in)
{
    return (ep & 0xFu) | (addr & 0x7Fu) << 4 | (type & 3u) << 11 | (dir_in ? 0x8000u : 0u);
}

int usbh_mfindex_ok(uint32_t mfindex)      /* the TT quirk (D7.6): wait while MFINDEX bits 2:0 == 0 */
{
    return (mfindex & 7u) != 0u;
}

uint32_t usbh_cntkctl(uint32_t read)       /* the value smp_usb_worker.S writes (spec 5.2), for T-ENC-U */
{
    return (read & ~(uint32_t)(USB_CNTKCTL_CLR_LO | USB_CNTKCTL_CLR_EVNTIS)) | (uint32_t)USB_CNTKCTL_SET;
}

/* spec 6.5: the per-packet bounds, the lower of the figure and the 10 s cap; n = ceil(wLength / MPS) */
uint32_t usbh_ctl_bound_ms(int to_hub, uint32_t wlen, uint32_t mps)
{
    uint32_t n, b;

    if (wlen == 0u) {
        return USBH_STATUS_MS;
    }
    if (mps == 0u) {
        mps = 8u;
    }
    n = (wlen + mps - 1u) / mps;
    b = (to_hub ? USBH_HUB_STAGE_MS : USBH_DEV_DATA_MS) * n + USBH_STATUS_MS;
    return b < USBH_XFER_CAP_MS ? b : USBH_XFER_CAP_MS;
}

/* spec 6.9 (ADR-0090 D11.1; footnote 113, p.420): FS/LS floor(log2(bInterval x 8)) clamped to [3, 10]; HS clamp(bInterval, 1, 16) - 1;
 * a HS hub's status endpoint with bInterval 0xFF reads 12 first (D9.2, the 12/07/2000 erratum) */
uint32_t usbh_ival(uint32_t cls, uint32_t binterval, int hub_status)
{
    uint32_t v, i = 0u;

    if (cls == USBH_SPD_HS) {
        if (hub_status && binterval == 0xFFu) {
            binterval = 12u;
        }
        if (binterval < 1u) {
            binterval = 1u;
        }
        if (binterval > 16u) {
            binterval = 16u;
        }
        return binterval - 1u;
    }
    v = binterval * 8u;
    while (v > 1u) {
        v >>= 1;
        i++;
    }
    if (i < 3u) {
        i = 3u;
    }
    if (i > 10u) {
        i = 10u;
    }
    return i;
}

/* the PSI dword's bit rate: PSIM x 1000^PSIE, by at most three multiplications in 64 bits (A7: no table, no division) */
uint64_t usbh_psi_rate(uint32_t dw)
{
    uint64_t r = PSI_PSIM(dw);
    uint32_t e = PSI_PSIE(dw);

    while (e > 0u) {
        r *= PSI_KILO;
        e--;
    }
    return r;
}

static int usbh_psi_is_hs(uint32_t d)           /* symmetric, PSIV != 0, 480,000,000 b/s (p.481-482) */
{
    return PSI_PLT(d) == 0u && PSI_PSIV(d) != 0u && usbh_psi_rate(d) == PSI_HS_RATE;
}

static int usbh_psi_guard_bad(uint32_t d)       /* guards (ii) and (iii), any PLT: PSIV 1 or 2; a 12 or 1.5 Mb/s rate */
{
    uint64_t r = usbh_psi_rate(d);

    return PSI_PSIV(d) == SPD_ID_FS || PSI_PSIV(d) == SPD_ID_LS || r == PSI_FS_RATE || r == PSI_LS_RATE;
}

/* A1.3.3 with the dated change (his N-9 b) and the C-7 fix (a): SELECT on the 10h set first - exactly one HS dword -> it; more than
 * one -> psic; none -> the 14h reading (the 10h set's dwords after the first, plus the witness), provided Next != 0 (the extent known)
 * and PSIC <= 3 (all of it logged), exactly one HS dword -> it, at = 14. THEN the guards (ii), (iii) judge ONLY the reading used. */
void usbh_psi_select(uint32_t psic, const uint32_t *d10, uint32_t haspast, uint32_t past, uint32_t next_nonzero, usbh_psisel_t *o)
{
    uint32_t i, n, nh, hs = 0u, k;
    uint32_t r14[4];

    o->why = USBH_WHY_PSIC;
    o->hs = 0u;
    o->at = 0u;
    o->nlog = psic < 4u ? psic : 4u;
    o->haspast = haspast;
    o->past = past;
    for (i = 0u; i < 4u; i++) {
        o->d[i] = i < o->nlog ? d10[i] : 0u;
    }
    nh = 0u;
    for (i = 0u; i < psic; i++) {
        if (usbh_psi_is_hs(d10[i])) {
            nh++;
            hs = i;
        }
    }
    if (nh > 1u) {
        return;
    }
    if (nh == 1u) {
        for (i = 0u; i < psic; i++) {
            if (usbh_psi_guard_bad(d10[i])) {
                return;
            }
        }
        o->why = 0u;
        o->hs = PSI_PSIV(d10[hs]);
        o->at = 10u;
        return;
    }
    if (!next_nonzero || psic > 3u || !haspast) {
        return;                            /* no 14h reading where the extent is unknown (N33 (l)) or not all of it is read */
    }
    n = 0u;
    for (i = 1u; i < psic; i++) {
        r14[n++] = d10[i];
    }
    r14[n++] = past;
    nh = 0u;
    k = 0u;
    for (i = 0u; i < n; i++) {
        if (usbh_psi_is_hs(r14[i])) {
            nh++;
            k = i;
        }
    }
    if (nh != 1u) {
        return;
    }
    for (i = 0u; i < n; i++) {
        if (usbh_psi_guard_bad(r14[i])) {
            return;
        }
    }
    o->why = 0u;
    o->hs = PSI_PSIV(r14[k]);
    o->at = 14u;
}

/* USB3 §8.9 (ADR-0088 A1): the Route String's tier-n field (4 bits) is the port at hub depth n; a device below a hub of depth d (the
 * root port's hub has depth 0) takes route | port << 4d */
uint32_t usbh_route(uint32_t parent_route, uint32_t parent_depth, uint32_t port)
{
    return (parent_route | (port & 0xFu) << (4u * parent_depth)) & SC_ROUTE_MASK;
}

/* ---- rings (spec 4.1, 6.4; xHCI §4.9.2) --------------------------------------------------------------------------------- */
void usbh_ring_init(usbh_ring_t *r, uint32_t pg)
{
    volatile uint32_t *p = usbh_pg(pg);
    uint32_t t[4], i;

    for (i = 0u; i < USBH_PW; i++) {
        p[i] = 0u;
    }
    r->pg = (uint16_t)pg;
    r->idx = 0u;
    r->cyc = 1u;
    usbh_trb_link(t, usbh_pg_pa(pg), 0u);        /* cycle 0 until the producer reaches it (W8) */
    for (i = 0u; i < 4u; i++) {
        p[USBH_LINK_IDX * 4u + i] = t[i];
    }
    usbh_hw_clean(p, USBH_RING_TRBS * USBH_TRB_BYTES);
}

uint64_t usbh_ring_enq_pa(const usbh_ring_t *r)
{
    return usbh_pg_pa(r->pg) + (uint64_t)r->idx * USBH_TRB_BYTES;
}

/* writes t at the enqueue with the producer cycle, the dword holding the cycle bit last; with defer the cycle bit is written inverted
 * and the index returned for usbh_ring_commit (the Setup TRB, spec 6.5); passing TRB 126 writes the Link TRB's cycle and toggles */
uint64_t usbh_ring_put(usbh_ring_t *r, const uint32_t t[4], int defer, uint32_t *def_idx)
{
    volatile uint32_t *p = usbh_pg(r->pg);
    uint32_t i = r->idx, c = r->cyc;
    uint64_t pa = usbh_ring_enq_pa(r);

    p[i * 4u + 0u] = t[0];
    p[i * 4u + 1u] = t[1];
    p[i * 4u + 2u] = t[2];
    p[i * 4u + 3u] = (t[3] & ~TRB_CYCLE) | (defer ? (c ^ 1u) : c);
    if (def_idx != NULL) {
        *def_idx = i | c << 8;
    }
    i++;
    if (i == USBH_LINK_IDX) {
        p[USBH_LINK_IDX * 4u + 3u] = (p[USBH_LINK_IDX * 4u + 3u] & ~TRB_CYCLE) | c;
        i = 0u;
        c ^= 1u;
    }
    r->idx = (uint8_t)i;
    r->cyc = (uint8_t)c;
    return pa;
}

void usbh_ring_commit(usbh_ring_t *r, uint32_t idx)
{
    volatile uint32_t *p = usbh_pg(r->pg);
    uint32_t i = idx & 0xFFu, c = (idx >> 8) & 1u;

    p[i * 4u + 3u] = (p[i * 4u + 3u] & ~TRB_CYCLE) | c;
    usbh_hw_clean(p, USBH_RING_TRBS * USBH_TRB_BYTES);
}

/* ---- commands (spec 6.4) ------------------------------------------------------------------------------------------------- */
int usbh_cmd_issue(const uint32_t t[4])
{
    if (S.cmd_busy) {
        return 0;
    }
    S.cmd_pa = usbh_ring_put(&S.cr, t, 0, NULL);
    usbh_hw_clean(usbh_pg(USBH_PG_CR), USBH_RING_TRBS * USBH_TRB_BYTES);
    S.cmd_busy = 1u;
    S.cmd_deadline = usbh_hw_now() + usbh_ms(USBH_CMD_MS);
    S.commands++;
    usbh_wr(S.db, 0u);                                           /* DB 0 target 0 (§4.6.1, p.92) */
    return 1;
}

void usbh_doorbell(uint32_t slot_id, uint32_t target)
{
    usbh_wr(S.db + 4u * (uint64_t)slot_id, target);
}

/* the command timeout (spec 6.4): CA = 1 (RW1S), the other bits kept as written (RCS); CRR = 0 bounded 5 s across steps, WHETHER OR
 * NOT the aborted command's own completion (or a Command Ring Stopped naming it) has resolved its waiter first: abort_on 1 = CA
 * written, CRR not yet seen 0 (the job engine waits: no next command before the ring stopped, p.93); 2 = CRR seen 0, the waiter not yet
 * resolved. [Gate 3 finding G3-F8, T-ENUM N24cmd: the waiter's resolution cleared the abort, so a CRR stuck at 1 never reached DEAD.] */
static void usbh_cmd_abort_check(void)
{
    uint32_t v;

    if (!S.cmd_busy && S.abort_on != 1u) {
        return;
    }
    if (!S.abort_on) {
        if (S.now < S.cmd_deadline) {
            return;
        }
        S.abort_on = 1u;
        S.abort_t = S.now;
        usbh_wr(S.op + XO_CRCR_LO, CRCR_CA | (S.cr.cyc & CRCR_RCS));
        usbh_wr(S.op + XO_CRCR_HI, 0u);
        return;
    }
    if (S.abort_on == 2u) {
        return;                                                  /* stopped: the waiter is resolved by its own event (N2-6) */
    }
    v = usbh_rd(S.op + XO_CRCR_LO);
    if (v != 0xFFFFFFFFu && (v & CRCR_CRR) == 0u) {
        S.abort_on = S.cmd_busy ? 2u : 0u;                       /* stopped; with its waiter already resolved, the abort is over */
        return;
    }
    if (S.now - S.abort_t >= usbh_ms(USBH_CRR_MS)) {
        usbh_dead(USBH_WHY_CMD);
    }
}

/* ---- ports (spec 6.10): every PORTSC write is (read & PRESERVE) | intended ------------------------------------------------ */
uint32_t usbh_portsc(uint32_t port)
{
    return usbh_rd(S.op + XO_PORTSC + XO_PORT_STRIDE * (uint64_t)(port - 1u));
}

void usbh_portsc_write(uint32_t port, uint32_t intended)
{
    uint32_t v = usbh_portsc(port);

    usbh_wr(S.op + XO_PORTSC + XO_PORT_STRIDE * (uint64_t)(port - 1u), (v & PS_PRESERVE) | intended);
}

/* the contexts of a slot: in = 0 the Output Device Context, 1 the Input Context (whose Input Control Context is DCI "-1") */
volatile uint32_t *usbh_ctx(uint32_t ws, uint32_t in, uint32_t dci)
{
    volatile uint32_t *p = usbh_pg(USBH_PG_SLOT0 + ws * USBH_SLOT_PAGES + (in ? USBH_SPG_IN : USBH_SPG_OUT));

    return p + (in ? (dci + 1u) : dci) * (S.ctxsz / 4u);
}

void usbh_slot_ctx_out(uint32_t ws, uint32_t *dw0, uint32_t *dw3)
{
    volatile uint32_t *c = usbh_ctx(ws, 0u, 0u);

    usbh_hw_civac(c, 64u);
    *dw0 = c[0];
    *dw3 = c[3];
}

/* ---- the start, W0-W14 (spec 6.2) ---------------------------------------------------------------------------------------- */
static int usbh_fail_start(uint32_t why)
{
    usbh_dead(why);
    return 0;
}

static int usbh_w5(void)
{
    uint64_t at = (uint64_t)XC_HCCP1_XECP(S.hcc1) * 4u, a;
    uint32_t n = 0u, d0, d2, psic, nx, i, found2 = 0u, d10[16], haspast = 0u, past = 0u, w[4], fs, ls;
    usbh_psisel_t sel;

    S.spd_hs = SPD_ID_HS;
    S.spd_fs = SPD_ID_FS;
    S.spd_ls = SPD_ID_LS;
    while (at != 0u) {
        if (n++ >= XCAP_MAX || at + 16u > S.xb_end - S.xb) {
            return usbh_fail_start(USBH_WHY_XECP);
        }
        d0 = usbh_rd(at);
        if (S.phase == USB_ST_DEAD) {
            return 0;
        }
        nx = XCAP_NEXT(d0);
        if (XCAP_ID(d0) == XCAP_PROTO) {
            d2 = usbh_rd(at + 8u);
            if (XP_MAJOR(d0) == 2u && found2 == 0u) {
                found2 = 1u;
                S.u2_first = XP_PORT_OFF(d2);
                S.u2_last = XP_PORT_OFF(d2) + XP_PORT_CNT(d2) - 1u;
                S.stype = XP_STYPE(usbh_rd(at + 12u));
                psic = XP_PSIC(d2);
                S.psic = psic;
                if (psic != 0u) {
                    /* A1.3.2: the extent first - with Next != 0, 10h + 4 x PSIC must lie inside 4 x Next */
                    if (nx != 0u && XP_PSI_OFF + 4u * psic > 4u * nx) {
                        return usbh_fail_start(USBH_WHY_XECP);
                    }
                    for (i = 0u; i < psic; i++) {
                        d10[i] = usbh_rd(at + XP_PSI_OFF + 4u * i);
                    }
                    a = XP_PSI_OFF + 4u * psic;
                    if (psic < 4u && nx != 0u && a + 4u <= 4u * (uint64_t)nx) {   /* the witness (REV N-7: none with Next = 0) */
                        past = usbh_rd(at + a);
                        haspast = 1u;
                    }
                    usbh_psi_select(psic, d10, haspast, past, nx != 0u, &sel);
                    /* the psi record AFTER the selection, BEFORE DEAD is declared (N-10): b..e the logged dwords, then the witness;
                     * hs/fs/ls 0 ("-") when no reading was selected; f = ls | at14 << 4 (spec 7.2) */
                    for (i = 0u; i < 4u; i++) {
                        w[i] = i < sel.nlog ? sel.d[i] : 0u;
                    }
                    if (haspast) {
                        w[sel.nlog] = past;
                    }
                    fs = sel.why == 0u ? SPD_ID_FS : 0u;
                    ls = sel.why == 0u ? SPD_ID_LS : 0u;
                    usbh_log(USBH_REC_PSI, USBH_NONE8, psic | sel.nlog << 4 | haspast << 7 | sel.hs << 8 | fs << 12,
                             w[0], w[1], w[2], w[3], ls | (sel.at == 14u ? 1u : 0u) << 4);   /* at="-" is hs = 0 */
                    if (sel.why != 0u) {
                        return usbh_fail_start(sel.why);
                    }
                    S.spd_hs = sel.hs;
                    if (sel.at == 14u) {
                        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_PSI14, sel.hs, 0u, 0u, 0u, 0u);
                    }
                }
            } else if (XP_MAJOR(d0) == 3u) {
                S.u3_first = XP_PORT_OFF(d2);
                S.u3_last = XP_PORT_OFF(d2) + XP_PORT_CNT(d2) - 1u;
            }
        }
        at = nx != 0u ? at + 4u * (uint64_t)nx : 0u;
    }
    if (!found2) {
        return usbh_fail_start(USBH_WHY_USB2);
    }
    return 1;
}

int usbh_xhci_start(void)
{
    usb_cells_t *c = S.cells;
    uint32_t v, i, cap0;
    uint64_t pa;
    volatile uint32_t *pg;

    S.xb = c->ctl.xhci_cpu_base;
    S.xb_end = S.xb + c->ctl.bar_size;
    /* W0 the DMA window; the block zeroed by volatile stores and civac'd whole (once) */
    if (!usbh_hw_dma_ok(usbh_hw_pa(&usbh_dma[0]), USBH_DMA_BYTES)) {
        return usbh_fail_start(USBH_WHY_DMA);
    }
    usbh_zero_pages(0u, USBH_PAGES);
    /* W1 caplen's validity BEFORE any other read */
    cap0 = usbh_rd(XC_CAPLEN);
    S.caplen = cap0 & 0xFFu;
    S.hciver = cap0 >> 16;
    if (S.caplen < XC_CAP_MIN || (S.caplen % 4u) != 0u || S.hciver == 0x0000u || S.hciver == 0xFFFFu) {
        S.caplen = 0u;                                           /* DEAD's guard reads "caplen failed W1" from this */
        return usbh_fail_start(USBH_WHY_CAPLEN);
    }
    S.hcs1 = usbh_rd(XC_HCSP1);
    S.hcs2 = usbh_rd(XC_HCSP2);
    S.hcc1 = usbh_rd(XC_HCCP1);
    S.db = usbh_rd(XC_DBOFF) & XC_DBOFF_MASK;
    S.rt = usbh_rd(XC_RTSOFF) & XC_RTSOFF_MASK;
    S.op = S.caplen;
    if (S.db + 4u * 256u > c->ctl.bar_size || S.rt + XR_IR0 + 0x20u > c->ctl.bar_size) {
        return usbh_fail_start(USBH_WHY_BAR);
    }
    S.ir = S.rt + XR_IR0;
    /* W2 CNR = 0, bounded 2,000 ms by 1 ms, in-step */
    if (!usbh_poll(S.op + XO_USBSTS, STS_CNR, 0u, USBH_CNR_MS, &v)) {
        return usbh_fail_start(v == 0xFFFFFFFFu ? USBH_WHY_UNREADABLE : USBH_WHY_CNR);
    }
    /* W3 HCH = 1 required (if 0: R/S = 0, HCH bounded 100 ms); then HCRST; HCRST = 0, then CNR = 0, each bounded 1,000 ms */
    if ((v & STS_HCH) == 0u) {
        usbh_wr(S.op + XO_USBCMD, usbh_rd(S.op + XO_USBCMD) & ~CMD_RS);
        if (!usbh_poll(S.op + XO_USBSTS, STS_HCH, STS_HCH, USBH_HCH_MS, &v)) {
            return usbh_fail_start(USBH_WHY_HCH);
        }
    }
    usbh_wr(S.op + XO_USBCMD, CMD_HCRST);
    if (!usbh_poll(S.op + XO_USBCMD, CMD_HCRST, 0u, USBH_HCRST_MS, &v)
        || !usbh_poll(S.op + XO_USBSTS, STS_CNR, 0u, USBH_HCRST_MS, &v)) {
        return usbh_fail_start(USBH_WHY_HCRST);
    }
    /* W4 PAGESIZE bit 0; MaxSlots >= 8; the scratchpad count <= 128; CSZ; MaxPorts; PPC */
    if ((usbh_rd(S.op + XO_PAGESIZE) & PAGESIZE_4K) == 0u) {
        return usbh_fail_start(USBH_WHY_PAGESIZE);
    }
    S.slots_hw = XC_HCSP1_SLOTS(S.hcs1);
    S.maxports = XC_HCSP1_PORTS(S.hcs1);
    S.spb = XC_HCSP2_SPB(S.hcs2);
    S.csz = XC_HCCP1_CSZ(S.hcc1);
    S.ppc = XC_HCCP1_PPC(S.hcc1);
    S.ctxsz = S.csz ? 64u : 32u;
    if (S.slots_hw < USBH_SLOTS) {
        return usbh_fail_start(USBH_WHY_SLOTS);
    }
    if (S.spb > USBH_SP_RESERVE) {
        return usbh_fail_start(USBH_WHY_SPB);
    }
    /* W5 the extended capabilities, the USB 2 Speed IDs (A1.3) */
    if (!usbh_w5()) {
        return 0;
    }
    /* W6 */
    usbh_wr(S.op + XO_CONFIG, (usbh_rd(S.op + XO_CONFIG) & ~CONFIG_SLOTS) | USBH_SLOTS);
    /* W7 DCBAA and the scratchpad array */
    pg = usbh_pg(USBH_PG_DCBAA);
    if (S.spb != 0u) {
        pa = usbh_pg_pa(USBH_PG_SPARR);
        pg[0] = (uint32_t)pa;
        pg[1] = (uint32_t)(pa >> 32);
        for (i = 0u; i < S.spb; i++) {
            pa = usbh_pg_pa(USBH_PG_SP0 + i);
            usbh_pg(USBH_PG_SPARR)[2u * i] = (uint32_t)pa;
            usbh_pg(USBH_PG_SPARR)[2u * i + 1u] = (uint32_t)(pa >> 32);
        }
    }
    usbh_hw_clean(usbh_pg(USBH_PG_DCBAA), USBH_PAGE);
    usbh_hw_clean(usbh_pg(USBH_PG_SPARR), USBH_PAGE);
    usbh_wr64(S.op + XO_DCBAAP_LO, usbh_pg_pa(USBH_PG_DCBAA));
    /* W8 the command ring; CRCR = page 3 | RCS 1 */
    usbh_ring_init(&S.cr, USBH_PG_CR);
    usbh_wr64(S.op + XO_CRCR_LO, usbh_pg_pa(USBH_PG_CR) | CRCR_RCS);
    /* W9 ERST entry 0 = {page 4, 128}; IMAN.IE = 0, IP cleared; ERSTSZ, ERDP, ERSTBA last */
    pg = usbh_pg(USBH_PG_ERST);
    pa = usbh_pg_pa(USBH_PG_ER);
    pg[0] = (uint32_t)pa;
    pg[1] = (uint32_t)(pa >> 32);
    pg[2] = USBH_RING_TRBS;
    pg[3] = 0u;
    usbh_hw_clean(pg, 64u);
    S.er.pg = USBH_PG_ER;
    S.er.idx = 0u;
    S.er.cyc = 1u;
    usbh_wr(S.ir + XI_IMAN, IMAN_IP);
    usbh_wr(S.ir + XI_ERSTSZ, 1u);
    usbh_wr64(S.ir + XI_ERDP_LO, pa);
    usbh_wr64(S.ir + XI_ERSTBA_LO, usbh_pg_pa(USBH_PG_ERST));
    /* W10 the readback after civac: DCBAA[0], ERST[0], the command ring's Link TRB */
    usbh_hw_civac(usbh_pg(USBH_PG_DCBAA), 64u);
    usbh_hw_civac(usbh_pg(USBH_PG_ERST), 64u);
    usbh_hw_civac(usbh_pg(USBH_PG_CR) + USBH_LINK_IDX * 4u, 64u);
    pa = S.spb != 0u ? usbh_pg_pa(USBH_PG_SPARR) : 0u;
    if (usbh_pg(USBH_PG_DCBAA)[0] != (uint32_t)pa || usbh_pg(USBH_PG_ERST)[0] != (uint32_t)usbh_pg_pa(USBH_PG_ER)
        || usbh_pg(USBH_PG_ERST)[2] != USBH_RING_TRBS || usbh_pg(USBH_PG_CR)[USBH_LINK_IDX * 4u] != (uint32_t)usbh_pg_pa(USBH_PG_CR)
        || TRB_TYPE(usbh_pg(USBH_PG_CR)[USBH_LINK_IDX * 4u + 3u]) != T_LINK) {
        return usbh_fail_start(USBH_WHY_MEM);
    }
    /* W11 Run: R/S 1, INTE 0, HSEE 0; HCH = 0 bounded 100 ms */
    usbh_wr(S.op + XO_USBCMD, CMD_RS);
    if (!usbh_poll(S.op + XO_USBSTS, STS_HCH, 0u, USBH_HCH_MS, &v)) {
        return usbh_fail_start(USBH_WHY_RUN);
    }
    usbh_log(USBH_REC_UP, USBH_NONE8, S.hciver, S.slots_hw | S.maxports << 8 | S.csz << 16 | S.ppc << 17 | S.spb << 20,
             S.u2_first | S.u2_last << 8 | S.stype << 16 | S.psic << 24, usbh_rd(S.ir + XI_IMAN), v, c->ctl.w50);
    pa = usbh_hw_pa(&usbh_dma[0]);
    usbh_log(USBH_REC_UP2, USBH_NONE8, 0u, (uint32_t)pa, (uint32_t)(pa >> 32), 0u, 0u, 0u);
    /* W12 the USB 2 root ports: PP, connections, every change bit cleared (one queue entry a port at most) */
    for (i = S.u2_first; i <= S.u2_last && i <= USBH_RPORTS; i++) {
        v = usbh_portsc(i);
        if ((v & PS_PP) == 0u && S.ppc) {
            usbh_portsc_write(i, PS_PP);
            S.rp[i].deb = 1u;
            S.rp[i].deb_end = usbh_hw_now() + usbh_ms(USBH_PP_MS);
        }
        if ((v & PS_CHANGES) != 0u) {
            usbh_portsc_write(i, v & PS_CHANGES);
        }
        if ((v & PS_CCS) != 0u) {
            usbh_port_change(i, 1u, (v & PS_PED) != 0u, v & 0xFFFFu, v >> 16);
        }
    }
    /* W13 the USB 3 root ports: changes cleared, an ss note if connected */
    for (i = S.u3_first; i != 0u && i <= S.u3_last && i <= USBH_RPORTS; i++) {
        v = usbh_portsc(i);
        if ((v & PS_CHANGES) != 0u) {
            usbh_portsc_write(i, v & PS_CHANGES);
        }
        if ((v & PS_CCS) != 0u) {
            usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_SS, i, 0u, 0u, 0u, 0u);
        }
    }
    if (S.phase == USB_ST_DEAD) {
        return 0;
    }
    S.phase = USB_ST_RUN;                                        /* W14 */
    usbh_publish();
    return 1;
}

/* ---- DEAD's R/S guard (spec 6.12) -------------------------------------------------------------------------------------- */
void usbh_xhci_dead_rs(void)
{
    uint32_t sts, cmd, v, rs = 1u, hch = 0u;

    if (S.caplen == 0u || S.guard != 0u) {
        rs = 1u;
    } else if ((sts = usbh_hw_rd32(S.xb + S.op + XO_USBSTS)) == 0xFFFFFFFFu || (sts & STS_CNR) != 0u) {
        rs = 1u;
    } else if ((cmd = usbh_hw_rd32(S.xb + S.op + XO_USBCMD)) == 0xFFFFFFFFu || (cmd & CMD_HCRST) != 0u) {
        rs = 1u;
    } else {
        rs = 0u;
        usbh_hw_wr32(S.xb + S.op + XO_USBCMD, cmd & ~CMD_RS);
        hch = 2u;
        {
            uint64_t t0 = usbh_hw_now(), next = t0;
            for (;;) {
                uint64_t t = usbh_hw_now();
                if (t >= next) {
                    v = usbh_hw_rd32(S.xb + S.op + XO_USBSTS);
                    if (v != 0xFFFFFFFFu && (v & STS_HCH) != 0u) {
                        hch = 1u;
                        break;
                    }
                    if (t - t0 >= usbh_ms(USBH_HCH_MS)) {
                        hch = v == 0xFFFFFFFFu ? 2u : 0u;
                        break;
                    }
                    next = t + usbh_ms(1u);
                }
            }
        }
    }
    usbh_log(USBH_REC_DEAD, USBH_NONE8, S.dead_why, rs, rs ? 0u : hch, 0u, 0u, 0u);
}

/* ---- the once-a-second USBSTS (spec 6.3, 6.12) ----------------------------------------------------------------------------- */
void usbh_xhci_second(void)
{
    uint32_t v = usbh_rd(S.op + XO_USBSTS);

    if (v == 0xFFFFFFFFu) {
        usbh_dead(USBH_WHY_UNREADABLE);
    } else if ((v & STS_HSE) != 0u) {
        usbh_dead(USBH_WHY_HSE);
    } else if ((v & STS_HCE) != 0u) {
        usbh_dead(USBH_WHY_HCE);
    } else if ((v & STS_HCH) != 0u) {
        usbh_dead(USBH_WHY_HALTED);
    }
}

/* ---- the event pass (spec 6.3; xHCI §4.9.4) --------------------------------------------------------------------------------- */
static void usbh_ev_dispatch(const uint32_t t[4])
{
    uint32_t type = TRB_TYPE(t[3]), cc = EV_CC(t[2]), v, port, ws;
    uint64_t pa = (uint64_t)t[1] << 32 | t[0];

    S.events++;
    if (type == T_EV_CCE) {
        if (S.cmd_busy && pa == S.cmd_pa) {
            S.cmd_busy = 0u;
            if (S.abort_on == 2u) {
                S.abort_on = 0u;                                 /* CRR already 0: the abort is over (G3-F8: 1 keeps waiting for it) */
            }
            usbh_enum_cce(cc, EV_SLOT(t[3]), pa);
        } else if (S.cmd_busy && cc == CC_CMD_STOPPED && S.abort_on != 0u) {
            /* a Command Ring Stopped event: if it names the pending TRB and no completion of its own has come, it never executed */
            if (pa == S.cmd_pa) {
                S.cmd_busy = 0u;
                if (S.abort_on == 2u) {
                    S.abort_on = 0u;
                }
                usbh_enum_cce(CC_CMD_ABORTED, 0u, pa);
            }
        }
        return;
    }
    if (type == T_EV_XFER) {
        ws = S.idmap[EV_SLOT(t[3])];
        if (ws == USBH_NONE8 || !S.s[ws].used) {
            S.late++;
            return;
        }
        usbh_enum_xfer_event(ws, EV_EPID(t[3]), cc, EV_RESIDUAL(t[2]), pa);
        return;
    }
    if (type == T_EV_PSC) {
        port = EV_PORT(t[0]);
        if (port == 0u || port > USBH_RPORTS) {
            return;
        }
        v = usbh_portsc(port);
        if ((v & PS_CHANGES) != 0u) {
            usbh_portsc_write(port, v & PS_CHANGES);
        }
        if (port >= S.u3_first && port <= S.u3_last && S.u3_first != 0u) {
            usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_SS, port, 0u, 0u, 0u, 0u);
            return;
        }
        if ((v & PS_PRC) != 0u && S.o[0].kind == OP_RRESET && S.cur.pref == port) {
            S.o[0].done = 1u;
            S.o[0].code = CC_SUCCESS;
            S.o[0].val = v;
        }
        if ((v & PS_OCC) != 0u) {
            usbh_log(USBH_REC_PORT, USBH_NONE8, port, v & 0xFFFFu, v >> 16, USBH_PEV_OC, 0u, 0u);
        }
        if ((v & PS_CSC) != 0u) {                         /* CSC = "Change in CCS" (Table 5-27, p.376); with CCS 1 and PED 0 on a live child:
                                                         * H9r (A2.1 rule 1), PED "shall automatically be cleared to 0 by a disconnect" (p.372) */
            usbh_port_change(port, (v & PS_CCS) != 0u, (v & PS_PED) != 0u, v & 0xFFFFu, v >> 16);
        }
        return;
    }
    if (type == T_EV_HC && cc == CC_EVENT_RING_FULL) {
        usbh_log(USBH_REC_NOTE, USBH_NONE8, USBH_NOTE_ERF, 1u, 0u, 0u, 0u, 0u);
    }
}

void usbh_xhci_events(void)
{
    volatile uint32_t *er = usbh_pg(USBH_PG_ER);
    uint32_t a[4], b[4], i, n = 0u, k;

    usbh_cmd_abort_check();
    for (;;) {
        i = S.er.idx;
        /* the double read, each with its own civac (Gate 2 C-5) */
        usbh_hw_civac(er + i * 4u, USBH_TRB_BYTES);
        for (k = 0u; k < 4u; k++) {
            a[k] = er[i * 4u + k];
        }
        usbh_hw_civac(er + i * 4u, USBH_TRB_BYTES);
        for (k = 0u; k < 4u; k++) {
            b[k] = er[i * 4u + k];
        }
        if (a[0] != b[0] || a[1] != b[1] || a[2] != b[2] || a[3] != b[3]) {
            break;                                               /* still being written: the next poll reads it again */
        }
        if ((a[3] & TRB_CYCLE) != S.er.cyc || n >= USBH_EV_PER_POLL) {
            break;
        }
        i++;
        if (i == USBH_RING_TRBS) {
            i = 0u;
            S.er.cyc ^= 1u;
        }
        S.er.idx = (uint8_t)i;
        n++;
        usbh_ev_dispatch(a);
        if (S.phase == USB_ST_DEAD) {
            return;
        }
    }
    if (n != 0u) {
        usbh_wr64(S.ir + XI_ERDP_LO, (usbh_pg_pa(USBH_PG_ER) + (uint64_t)S.er.idx * USBH_TRB_BYTES) | ERDP_EHB);
        S.erdp_writes++;
    }
}
