/*
 * fake_xhc.c - R0567 Gate 3 (spec 11, T-SEQ): the seam of usb_probe_hw.h bound to a scripted fake (fake_xhc.h says what it models).
 * Model in force: Opus 5.5. Time is fake: usbp_hw_now() advances one tick per call and usbp_hw_freq() is 1,000,000, so one tick is one
 * microsecond and every transcript is deterministic.
 */
#include "fake_xhc.h"
#include "usb_probe_hw.h"
#include "pcie_rpi4.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

#define BLK        (133u * 4096u)          /* spec 4: the probe's DMA block */
#define FAKE_PA    0x00200000ull           /* where the fake says the block lies (below 0xC000_0000) */
#define RC_WORDS   (0x9310u / 4u)
#define TH         0x000138C0u
#define ONES       0xFFFFFFFFu
#define XS_MAX     0x10000u

static fake_script_t S;
static uint64_t g_t;
static char g_tx[1u << 21];
static size_t g_txn;
static char g_vio[8192];
static size_t g_vion;
static uint32_t g_rc[RC_WORDS];
static int g_perst = 0;              /* PERST# asserted */
static uint64_t g_perst_rel;         /* when it was released */
static int g_link_dead;
static uint64_t g_bounce_from, g_bounce_to;
static uint64_t g_link_up_at;
static uint32_t g_mdio_addr, g_mdio[32];
static uint32_t g_cfg_cmd, g_bar0, g_bar1, g_bar0_sizing, g_bar1_sizing;
static int g_notified, g_notified_b, g_fw, g_ev_ok, g_ever_cmd;
static uint32_t g_w50_first, g_last_id_read;
static int g_w50_first_set;
static uint64_t g_fw_at;
/* the controller */
static uint32_t c_usbcmd, c_config, c_crcr_lo, c_crcr_hi, c_dcbaap_lo, c_dcbaap_hi, c_portsc[8];
static int c_halted, c_cnr_forced, c_in_reset, c_dcbaap_written, c_sts_ones;
static uint64_t c_halt_at, c_run_at, c_reset_end;
static uint32_t c_iman, c_erstsz, c_erstba_lo, c_erstba_hi, c_erdp_lo, c_erdp_hi;
static int c_erdp_prev_set;
static uint64_t c_erdp_prev;
static uint64_t c_cr_deq;
static int c_rcs;
static uint64_t c_er_base;
static uint32_t c_er_size, c_er_enq, c_er_deq;
static int c_er_ok, c_pcs;
static uint32_t c_pend[512][4];
static uint32_t c_pend_n;
static int g_xb;
static int g_fail_seen, g_cmd_after_fail, g_sts_after_fail;
/* the cache model */
static volatile uint8_t *g_cpu;
static int g_prefill;
static uint8_t g_dram[BLK], g_shadow[BLK];
static int g_torn_pending, g_torn_armed;
static uint64_t g_torn_off;
static int g_corrupt_done;
static uint32_t g_mbox_n, g_mbox_tag[16], g_mbox_req[16];
/* revision 5 (A1.9) */
static int g_isr_a;                  /* the fake's ISR_EL1.A, sticky once set (C2: L5 to L24 all 1) */
static int g_sw_cleared;             /* a write of SW_INIT_1 with bit 1 = 0 has been made (S1's release) */
static int g_guard_read;             /* a read of SW_INIT_1 showed bit 1 = 0 after that write: A1.2 (ii) applies from here */
static int g_swinit_read;            /* the first SW_INIT_1 read has been made (isr_at_swinit) */

static void vio(const char *fmt, ...)
{
    va_list ap;
    char b[256];

    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    if (strstr(g_vio, b) == NULL && g_vion + strlen(b) + 3 < sizeof g_vio) {
        g_vion += (size_t)snprintf(g_vio + g_vion, sizeof g_vio - g_vion, "%s; ", b);
    }
}

void fake_reset(const fake_script_t *s)
{
    S = *s;
    if (S.bar_size == 0u) S.bar_size = 0x10000u;
    if (S.cap0 == 0u) S.cap0 = 0x01000020u;
    if (S.noop_code == 0u) S.noop_code = 1u;
    if (S.enslot_code == 0u) S.enslot_code = 1u;
    if (S.hcs1 == 0u) S.hcs1 = 0x05000120u;      /* 32 slots, 1 interrupter, 5 ports */
    if (S.hcs2 == 0u) S.hcs2 = 0x200000F1u;      /* spb 4 (31:27 = 4), erstmax 15, ist 1 */
    if (S.hcc1 == 0u) S.hcc1 = 0x01400009u;      /* xecp 0x140 (byte 0x500), ppc 1, ac64 1 */
    if (S.dboff == 0u) S.dboff = 0x800u;
    if (S.rtsoff == 0u) S.rtsoff = 0x600u;
    S.pagesize = S.pagesize_zero ? 0u : 1u;
    g_t = 1000u;
    g_txn = 0u; g_tx[0] = '\0';
    g_vion = 0u; g_vio[0] = '\0';
    memset(g_rc, 0, sizeof g_rc);
    g_rc[PCIE_RPI4_SW_INIT_1 / 4u] = S.swinit0_zero ? 0u : 0x00000003u;   /* C2's L2: bridge reset and PERST# asserted at handover */
    g_isr_a = 0; g_sw_cleared = 0; g_guard_read = 0; g_swinit_read = 0;
    g_rc[0x0000u / 4u] = 0x271114E4u;            /* the root port's ID */
    g_rc[0x0004u / 4u] = 0x00100000u;
    g_rc[0x0008u / 4u] = 0x06040010u;
    g_rc[0x000Cu / 4u] = 0x00010000u;
    g_rc[PCIE_RPI4_REVISION / 4u] = 0x00000304u;
    g_rc[PCIE_RPI4_HARD_DEBUG / 4u] = 0x08200002u;
    g_rc[PCIE_RPI4_LNKSTA_DWORD / 4u] = 0x00120000u;
    g_rc[PCIE_RPI4_PRIV1_LINK_CAP / 4u] = 0x00000C00u;
    g_perst = (int)(g_rc[PCIE_RPI4_SW_INIT_1 / 4u] & 1u); g_perst_rel = 0u; g_link_dead = 0; g_bounce_from = g_bounce_to = 0u; g_link_up_at = 0u;
    g_mdio_addr = 0u; memset(g_mdio, 0, sizeof g_mdio); g_mdio[2] = 0x1234u;
    g_cfg_cmd = 0u; g_bar0 = S.bar_type == 2 ? 0x4u : (S.bar_type == 1 ? 0x2u : 0x0u); g_bar1 = 0u;
    g_bar0_sizing = g_bar1_sizing = 0u;
    g_notified = g_notified_b = 0; g_fw = S.fw_preloaded; g_ev_ok = 0; g_ever_cmd = 0;
    g_w50_first = 0u; g_w50_first_set = 0; g_last_id_read = 0u; g_fw_at = 0u;
    c_usbcmd = 0u; c_config = 0u; c_crcr_lo = c_crcr_hi = c_dcbaap_lo = c_dcbaap_hi = 0u;
    for (int i = 0; i < 8; i++) c_portsc[i] = 0x000002A0u;   /* PP, PLS RxDetect */
    c_halted = !S.hch0_before_reset;
    if (S.hch0_before_reset) c_usbcmd = 1u;   /* running from the firmware: R/S = 1 */
    c_cnr_forced = 0; c_in_reset = 0; c_dcbaap_written = 0; c_sts_ones = 0;
    c_halt_at = c_run_at = c_reset_end = 0u;
    c_iman = c_erstsz = c_erstba_lo = c_erstba_hi = c_erdp_lo = c_erdp_hi = 0u; c_erdp_prev_set = 0; c_erdp_prev = 0u;
    c_cr_deq = 0u; c_rcs = 1; c_er_base = 0u; c_er_size = c_er_enq = c_er_deq = 0u; c_er_ok = 0; c_pcs = 1; c_pend_n = 0u;
    g_xb = 0; g_fail_seen = 0; g_cmd_after_fail = 0; g_sts_after_fail = 0;
    g_prefill = 1;
    memset(g_dram, 0xA5, sizeof g_dram);
    memset(g_shadow, 0xA5, sizeof g_shadow);
    g_torn_pending = 0; g_torn_armed = S.torn_once; g_torn_off = 0u; g_corrupt_done = 0;
    g_mbox_n = 0u;
}

const char *fake_transcript(void) { return g_tx; }
const char *fake_violations(void) { return g_vio; }
int fake_dcbaap_written(void) { return c_dcbaap_written; }
int fake_xb_accesses(void) { return g_xb; }
int fake_usbcmd_reads_after_fail(void) { return g_cmd_after_fail; }
int fake_usbsts_reads_after_fail(void) { return g_sts_after_fail; }
uint32_t fake_mbox_count(void) { return g_mbox_n; }
uint32_t fake_mbox_tag(uint32_t i) { return g_mbox_tag[i]; }
uint32_t fake_mbox_req(uint32_t i) { return g_mbox_req[i]; }

/* ---- time, console, ISR ---------------------------------------------------------------------------------------------------- */
uint64_t usbp_hw_now(void) { return g_t++; }
uint64_t usbp_hw_now_sync(void) { return g_t++; }   /* revision 5 (A1.8): the fake clock advances exactly as usbp_hw_now's */
uint64_t usbp_hw_freq(void) { return 1000000u; }
uint32_t usbp_hw_isr(void)
{
    if (S.isr_at_l0 || g_isr_a) return 1u << 8;
    if (S.isr_at_run && c_run_at != 0u) return 1u << 8;
    return 0u;
}
void usbp_hw_puts(const char *s)
{
    size_t n = strlen(s);

    if (g_txn + n + 1 < sizeof g_tx) {
        memcpy(g_tx + g_txn, s, n + 1);
        g_txn += n;
    }
    if (strncmp(s, "[USBP] FAIL ", 12) == 0) g_fail_seen = 1;
}
void usbp_hw_flush(void) {}
int usbp_hw_dma_ok(uint64_t pa, uint64_t len)
{
    if (pa != FAKE_PA || len != BLK) vio("dma_ok asked for 0x%llx+%llu, not the block", (unsigned long long)pa, (unsigned long long)len);
    return !S.dma_bad;
}

/* ---- the DMA block: the CPU's view is the probe's array (its "cache"); g_dram the controller's -------------------------------- */
uint64_t usbp_hw_pa(const volatile void *p)
{
    if (g_cpu == NULL) g_cpu = (volatile uint8_t *)p;
    if (g_prefill) {
        g_prefill = 0;
        memset((void *)g_cpu, 0x5A, BLK);   /* garbage the probe must overwrite */
    }
    if ((const volatile uint8_t *)p < g_cpu || (const volatile uint8_t *)p >= g_cpu + BLK) {
        vio("pa() of an address outside the DMA block");
        return 0u;
    }
    return FAKE_PA + (uint64_t)((const volatile uint8_t *)p - g_cpu);
}

static int blk_off(const volatile void *p, uint32_t n, uint64_t *a, uint64_t *e)
{
    uint64_t o;

    if (g_cpu == NULL || (const volatile uint8_t *)p < g_cpu || (const volatile uint8_t *)p + n > g_cpu + BLK) {
        vio("cache maintenance outside the DMA block");
        return 0;
    }
    o = (uint64_t)((const volatile uint8_t *)p - g_cpu);
    *a = o & ~63ull;
    *e = (o + n + 63u) & ~63ull;
    return 1;
}

static void line_writeback(uint64_t a)
{
    if (memcmp((const void *)(g_cpu + a), g_shadow + a, 64) != 0) {   /* dirty */
        memcpy(g_dram + a, (const void *)(g_cpu + a), 64);
        memcpy(g_shadow + a, (const void *)(g_cpu + a), 64);
    }
}

void usbp_hw_clean(const volatile void *p, uint32_t n)
{
    uint64_t a, e;

    if (!blk_off(p, n, &a, &e)) return;
    for (; a < e; a += 64u) line_writeback(a);
}

void usbp_hw_civac(const volatile void *p, uint32_t n)
{
    uint64_t a, e;

    if (!blk_off(p, n, &a, &e)) return;
    for (; a < e; a += 64u) {
        line_writeback(a);
        if (S.dram_corrupt && !g_corrupt_done && a == 2u * 4096u) {   /* the ERST entry's line: DRAM changes under it */
            g_dram[a + 8] ^= 0x01u;
            g_corrupt_done = 1;
        }
        memcpy((void *)(g_cpu + a), g_dram + a, 64);
        memcpy(g_shadow + a, g_dram + a, 64);
        if (g_torn_pending && g_torn_off >= a && g_torn_off < a + 64u) {   /* the event read half-written, once */
            uint32_t junk = 0xDEADBEEFu;
            memcpy((void *)(g_cpu + g_torn_off + 8u), &junk, 4);
            memcpy(g_shadow + g_torn_off + 8u, &junk, 4);
            g_torn_pending = 0;
        }
    }
}

static uint32_t dram32(uint64_t pa)
{
    uint32_t v;

    if (pa < FAKE_PA || pa + 4u > FAKE_PA + BLK) { vio("the controller read 0x%llx outside the block", (unsigned long long)pa); return 0u; }
    memcpy(&v, g_dram + (pa - FAKE_PA), 4);
    return v;
}

static void dram_w32(uint64_t pa, uint32_t v)
{
    if (pa < FAKE_PA || pa + 4u > FAKE_PA + BLK) { vio("the controller wrote 0x%llx outside the block", (unsigned long long)pa); return; }
    memcpy(g_dram + (pa - FAKE_PA), &v, 4);
}

/* ---- the link ------------------------------------------------------------------------------------------------------------ */
static int link_up(void)
{
    if (g_link_dead || g_perst) return 0;
    if (g_bounce_to != 0u && g_t >= g_bounce_from && g_t < g_bounce_to) return 0;
    if (S.link_delay_us < 0) return g_perst_rel == 0u;   /* the bootloader's link, until the probe's own PERST# */
    if (g_perst_rel != 0u && g_t - g_perst_rel < (uint64_t)S.link_delay_us) return 0;
    if (g_link_up_at == 0u) g_link_up_at = g_t;
    return 1;
}

/* ---- the controller -------------------------------------------------------------------------------------------------------- */
static void ev_flush(void)
{
    while (c_pend_n > 0u && c_er_ok && (c_er_enq + 1u) % c_er_size != c_er_deq) {
        uint64_t a = c_er_base + 16u * c_er_enq;
        dram_w32(a, c_pend[0][0]);
        dram_w32(a + 4u, c_pend[0][1]);
        dram_w32(a + 8u, c_pend[0][2]);
        dram_w32(a + 12u, (c_pend[0][3] & ~1u) | (uint32_t)c_pcs);
        if (g_torn_armed) { g_torn_armed = 0; g_torn_pending = 1; g_torn_off = a - FAKE_PA; }
        memmove(c_pend[0], c_pend[1], (c_pend_n - 1u) * sizeof c_pend[0]);
        c_pend_n--;
        if (++c_er_enq == c_er_size) { c_er_enq = 0u; c_pcs ^= 1; }
    }
}

static void ev_post(uint32_t d0, uint32_t d1, uint32_t d2, uint32_t d3)
{
    if (c_pend_n < 512u) { c_pend[c_pend_n][0] = d0; c_pend[c_pend_n][1] = d1; c_pend[c_pend_n][2] = d2; c_pend[c_pend_n][3] = d3; c_pend_n++; }
    ev_flush();
}

static int running(void) { return (c_usbcmd & 1u) && !c_halted; }

static void tick_state(void)
{
    if (c_in_reset && !S.hcrst_stuck && g_t >= c_reset_end) {
        c_in_reset = 0;
        c_usbcmd = 0u; c_config = 0u; c_crcr_lo = c_crcr_hi = 0u; c_dcbaap_lo = c_dcbaap_hi = 0u;
        c_iman = c_erstsz = c_erstba_lo = c_erstba_hi = c_erdp_lo = c_erdp_hi = 0u; c_er_ok = 0; c_halted = 1;
        if (S.hcrst_cnr_stuck) c_cnr_forced = 1;
    }
    if (c_halt_at != 0u && g_t >= c_halt_at) { c_halted = 1; c_halt_at = 0u; }
}

static int cnr(void)
{
    if (c_cnr_forced) return 1;
    if (c_in_reset && !S.hcrst_stuck) return 1;
    if (!g_fw) return 1;
    if (S.cnr_stuck) return 1;
    return g_t < g_fw_at + 20000u;
}

static uint32_t usbsts(void)
{
    if (S.sts_ones || c_sts_ones) return ONES;
    return (c_halted ? 1u : 0u) | (cnr() ? 0x800u : 0u);
}

static void do_doorbell(void)
{
    int guard = 0;

    if (S.noop_ignore) return;
    for (;;) {
        uint32_t d0 = dram32(c_cr_deq), d1 = dram32(c_cr_deq + 4u), d3 = dram32(c_cr_deq + 12u);
        uint32_t type = (d3 >> 10) & 0x3Fu;
        uint64_t at = c_cr_deq;

        if (++guard > 64 || (int)(d3 & 1u) != c_rcs) return;
        if (type == 6u) {
            c_cr_deq = ((uint64_t)d1 << 32 | d0) & ~0xFull;
            if (d3 & 2u) c_rcs ^= 1;
            continue;
        }
        c_cr_deq += 16u;
        if (type == 23u) {
            ev_post((uint32_t)at, (uint32_t)(at >> 32), S.noop_code << 24, (33u << 10));
        } else if (type == 9u) {
            uint64_t dcbaa = (uint64_t)c_dcbaap_hi << 32 | c_dcbaap_lo;
            uint32_t spb = (((S.hcs2 >> 21) & 0x1Fu) << 5) | ((S.hcs2 >> 27) & 0x1Fu);
            if (!c_dcbaap_written || (c_config & 0xFFu) == 0u) return;   /* the hang at the first Enable Slot (U1) */
            if (spb > 0u) {
                uint64_t sa = (uint64_t)dram32(dcbaa + 4u) << 32 | dram32(dcbaa);
                for (uint32_t k = 0; k < spb; k++) {
                    uint64_t pg = (uint64_t)dram32(sa + 8u * k + 4u) << 32 | dram32(sa + 8u * k);
                    if (pg == 0u || (pg & 0xFFFu) != 0u || pg < FAKE_PA || pg + 4096u > FAKE_PA + BLK) return;   /* stale scratchpad: hang */
                }
            }
            ev_post((uint32_t)at, (uint32_t)(at >> 32), S.enslot_code << 24, ((S.enslot_code == 1u ? 1u : 0u) << 24) | (33u << 10));
        } else {
            vio("a command TRB of type %u", type);
            return;
        }
    }
}

static uint32_t xb_rd(uint32_t off)
{
    uint32_t caplen = S.cap0 & 0xFFu, op = caplen, rt = S.rtsoff, ir = rt + 0x20u;

    tick_state();
    if (S.cap0 == ONES) return ONES;
    if (off == 0x00u) return S.cap0;
    if (off == 0x04u) return S.hcs1;
    if (off == 0x08u) return S.hcs2;
    if (off == 0x0Cu) return 0u;
    if (off == 0x10u) return S.hcc1;
    if (off == 0x14u) return S.dboff;
    if (off == 0x18u) return S.rtsoff;
    if (off == 0x1Cu) return 0u;
    if (off == op) { if (g_fail_seen) g_cmd_after_fail++; return c_usbcmd | (c_in_reset ? 2u : 0u); }
    if (off == op + 0x04u) { if (g_fail_seen) g_sts_after_fail++; return usbsts(); }
    if (off == op + 0x08u) return S.pagesize;
    if (off == op + 0x18u) return c_crcr_lo & 0x8u;
    if (off == op + 0x30u) return c_dcbaap_lo;
    if (off == op + 0x38u) return c_config;
    if (off >= op + 0x400u && off < op + 0x400u + 0x10u * 8u && ((off - op - 0x400u) & 0xFu) == 0u) return c_portsc[(off - op - 0x400u) / 0x10u];
    if (off == ir + 0x00u) return c_iman;
    if (off == ir + 0x08u) return c_erstsz;
    {   /* the extended capabilities */
        uint32_t x = (S.hcc1 >> 16) << 2;
        if (off >= x && off < x + 16u * (S.xecp_chain ? (uint32_t)S.xecp_chain : 3u)) {
            uint32_t e = (off - x) / 16u, w = ((off - x) % 16u) / 4u, n = S.xecp_chain ? (uint32_t)S.xecp_chain : 3u;
            uint32_t next = (e + 1u < n) ? 4u : 0u;
            if (e >= n) return 0u;
            if (S.xecp_chain) return w == 0 ? (1u | (next << 8)) : 0u;
            if (e == 0u) return w == 0 ? (0x01u | (next << 8)) : 0u;                       /* USB Legacy Support */
            if (e == 1u) { const uint32_t d[4] = { 0x02000002u | (next << 8), 0x20425355u, 0x00160101u, 0x00000000u }; return d[w]; }   /* USB 2.0, port 1, HSO IHI */
            { const uint32_t d[4] = { 0x03000002u | (next << 8), 0x20425355u, 0x00000402u, 0x00000000u }; return d[w]; }               /* USB 3.0, ports 2-5 */
        }
    }
    return 0u;
}

static void xb_wr(uint32_t off, uint32_t v)
{
    uint32_t caplen = S.cap0 & 0xFFu, op = caplen, rt = S.rtsoff, ir = rt + 0x20u;
    int is_op = off >= op && off < op + 0x800u, is_rt = off >= rt && off < rt + 0x40u;

    tick_state();
    if (off < 0x20u) { vio("a write to a capability register (0x%x)", off); return; }
    if (off == S.dboff) {
        if (c_in_reset) vio("a doorbell while HCRST = 1");
        if (!running()) { vio("a doorbell before Run"); return; }
        if (v != 0u) vio("doorbell 0 written 0x%x", v);
        do_doorbell();
        return;
    }
    if ((is_op || is_rt) && c_in_reset) vio("an Operational or Runtime write while HCRST = 1");
    if (is_op && off != op + 0x04u && cnr()) vio("an Operational write before CNR = 0 (offset 0x%x)", off - op);
    if (off == op) {
        if (v & 4u) vio("USBCMD written with INTE set");
        if ((v & 2u) && !c_halted) vio("HCRST set while HCH = 0");
        if (v & 2u) { c_in_reset = 1; c_reset_end = g_t + 5000u; c_usbcmd = v & ~2u; return; }
        if ((v & 1u) && !(c_usbcmd & 1u)) {
            c_usbcmd = v;
            if (!S.run_stuck) {
                c_halted = 0;
                c_run_at = g_t;
                for (int k = 0; k < S.psc_events; k++) ev_post(1u << 24, 0u, 1u << 24, 34u << 10);
                c_portsc[0] = 0x400202E1u;   /* C2's L22: CCS 1, PED 0, PLS 7 (Polling), PP 1, CSC, DR; no port reset */
            }
            return;
        }
        if (!(v & 1u) && (c_usbcmd & 1u)) {
            if (S.sts_ones_after_stop && !c_halted) c_sts_ones = 1;
            if (!S.stop_stuck) c_halt_at = g_t + 1000u;
        }
        c_usbcmd = v;
        return;
    }
    if (off == op + 0x18u) { c_crcr_lo = v; c_cr_deq = (c_cr_deq & ~0xFFFFFFFFull) | (v & ~0x3Fu); c_rcs = (int)(v & 1u); return; }
    if (off == op + 0x1Cu) { c_crcr_hi = v; c_cr_deq = ((uint64_t)v << 32) | (c_cr_deq & 0xFFFFFFFFull); return; }
    if (off == op + 0x30u) { c_dcbaap_lo = v; c_dcbaap_written = 1; return; }
    if (off == op + 0x34u) { c_dcbaap_hi = v; return; }
    if (off == op + 0x38u) { c_config = v; return; }
    if (off == ir + 0x00u) { if (v & 2u) vio("IMAN written with IE set"); c_iman = v; return; }
    if (off == ir + 0x08u) { c_erstsz = v; return; }
    if (off == ir + 0x10u || off == ir + 0x14u) {
        if (!c_halted) vio("ERSTBA written while HCH = 0");
        if (off == ir + 0x10u) { c_erstba_lo = v; return; }
        c_erstba_hi = v;
        {   /* the interrupter starts using the table: ERST[0] read from DRAM */
            uint64_t t = (uint64_t)c_erstba_hi << 32 | c_erstba_lo;
            uint64_t base = (uint64_t)dram32(t + 4u) << 32 | dram32(t);
            uint32_t sz = dram32(t + 8u) & 0xFFFFu;
            c_er_ok = (c_erstsz & 0xFFFFu) == 1u && sz >= 16u && sz <= 4096u && (base & 63u) == 0u && base >= FAKE_PA && base + 16u * sz <= FAKE_PA + BLK;
            c_er_base = base; c_er_size = sz; c_er_enq = 0u; c_er_deq = 0u; c_pcs = 1;
            ev_flush();
        }
        return;
    }
    if (off == ir + 0x18u || off == ir + 0x1Cu) {
        uint64_t now;
        if (off == ir + 0x18u) c_erdp_lo = v; else c_erdp_hi = v;
        if (off == ir + 0x18u) {
            now = (uint64_t)c_erdp_hi << 32 | v;
            if (c_erdp_prev_set && now == c_erdp_prev) vio("two equal ERDP writes in a row");
            c_erdp_prev = now; c_erdp_prev_set = 1;
            if (c_er_ok) { c_er_deq = (uint32_t)(((now & ~0xFull) - c_er_base) / 16u) % c_er_size; ev_flush(); }
        }
        return;
    }
}

/* ---- the root complex and bus 1 ------------------------------------------------------------------------------------------ */
static uint32_t cfg1_rd(uint32_t o)
{
    if (o == 0x00u) {
        uint32_t id = 0x34831106u;
        if (S.id_delay_us < 0) id = ONES;
        else if (S.id_delay_us > 0 && (g_link_up_at == 0u || g_t - g_link_up_at < (uint64_t)S.id_delay_us)) id = ONES;
        if (S.ones_after_a && g_notified && !g_notified_b) id = ONES;
        g_last_id_read = id;
        return id;
    }
    if (o == 0x04u) return g_cfg_cmd | 0x00100000u;
    if (o == 0x08u) return 0x0C033001u;
    if (o == 0x0Cu) return 0x00000010u;
    if (o == 0x10u) { if (g_bar0_sizing) { g_bar0_sizing = 0; return ~(S.bar_size - 1u) | (g_bar0 & 0xFu); } return g_bar0; }
    if (o == 0x14u) { if (g_bar1_sizing) { g_bar1_sizing = 0; return S.bar_4g ? 0xFFFFFFFEu : ONES; } return g_bar1; }
    if (o == 0x50u) {
        uint32_t w = (g_fw && !S.w50_still && g_notified) ? S.w50_post : S.w50_pre;
        if (S.ones_after_a && g_notified && !g_notified_b) w = ONES;
        if (!g_w50_first_set) { g_w50_first = w; g_w50_first_set = 1; }
        else if (g_notified) g_ev_ok = g_last_id_read != ONES && w != ONES && (w != g_w50_first || w >= TH);
        return w;
    }
    if (o == 0x60u) return 0x00002030u;
    return 0u;
}

static void cfg1_wr(uint32_t o, uint32_t v)
{
    if (o == 0x04u) {
        g_cfg_cmd = v & 0xFFFFu;
        if (v & 6u) g_ever_cmd = 1;
        if (S.link_lost_at_cmd && (v & 2u)) g_link_dead = 1;
        return;
    }
    if ((o == 0x10u || o == 0x14u) && v == ONES && (g_cfg_cmd & 2u)) vio("BAR sized with memory decode on");   /* A1.11 (a.2) */
    if (o == 0x10u) {
        if (v == ONES) { g_bar0_sizing = 1; return; }
        g_bar0 = (v & ~(S.bar_size - 1u) & 0xFFFFFFF0u) | (g_bar0 & 0xFu);
        return;
    }
    if (o == 0x14u) { if (v == ONES) { g_bar1_sizing = 1; return; } g_bar1 = v; return; }
}

static int xb_mapped(void)
{
    return (g_cfg_cmd & 2u) && (g_bar0 & 0xFFFFFFF0u) == (uint32_t)PCIE_RPI4_OUT_PCIE && (S.bar_type != 2 || g_bar1 == 0u);
}

uint32_t usbp_hw_rd32(uint64_t pa)
{
    if (pa >= PCIE_RPI4_RC_BASE && pa < PCIE_RPI4_RC_BASE + PCIE_RPI4_RC_SIZE) {
        uint32_t off = (uint32_t)(pa - PCIE_RPI4_RC_BASE);
        if (off != PCIE_RPI4_SW_INIT_1 && (g_rc[PCIE_RPI4_SW_INIT_1 / 4u] & 2u)) {   /* A1.2 (i), FIRST: before STATUS, MDIO, EXT_CFG */
            vio("a root-complex access at 0x%x with the bridge in reset", off);
            g_isr_a = 1;   /* a model of C2's association [INF], not a fact */
            return 0u;
        }
        if (off & 3u) { vio("an unaligned root-complex read 0x%x", off); return 0u; }
        if (off == PCIE_RPI4_SW_INIT_1) {
            uint32_t v = g_rc[off / 4u];
            if (S.isr_at_swinit && !g_swinit_read) g_isr_a = 1;
            g_swinit_read = 1;
            if (g_sw_cleared && !(v & 2u)) g_guard_read = 1;
            return v;
        }
        if (off == PCIE_RPI4_STATUS) return (S.endpoint ? 0u : 0x80u) | (link_up() ? 0x30u : 0u);
        if (off == PCIE_RPI4_MDIO_WR) return S.mdio_timeout ? 0x80000000u : 0u;
        if (off == PCIE_RPI4_MDIO_RD) return (g_mdio_addr >> 20) == 1u ? (0x80000000u | g_mdio[g_mdio_addr & 0x1Fu]) : 0u;
        if (off >= PCIE_RPI4_EXT_CFG_DATA && off < PCIE_RPI4_EXT_CFG_DATA + 0x1000u) {
            if (!link_up()) { vio("a bus-1 access without link"); return ONES; }
            if (g_rc[PCIE_RPI4_EXT_CFG_INDEX / 4u] != 0x00100000u) vio("EXT_CFG_INDEX is not bus 1");
            return cfg1_rd(off - PCIE_RPI4_EXT_CFG_DATA);
        }
        return g_rc[off / 4u];
    }
    if (pa >= PCIE_RPI4_OUT_CPU && pa < PCIE_RPI4_OUT_CPU + PCIE_RPI4_OUT_SIZE) {
        uint32_t off = (uint32_t)(pa - PCIE_RPI4_OUT_CPU);
        g_xb++;
        if (off & 3u) { vio("an unaligned XB access (0x%x)", off); return ONES; }
        if (!link_up()) { vio("a bus-1 access without link"); return ONES; }
        if (!g_ev_ok) vio("a read of XB before evidence");
        if (!xb_mapped()) { vio("an XB access with BAR0 or memory space not set"); return ONES; }
        if (off >= S.bar_size) { vio("an XB access beyond the BAR (0x%x)", off); return ONES; }
        if (!g_fw) return ONES;
        return xb_rd(off);
    }
    vio("a read outside the path (0x%llx)", (unsigned long long)pa);
    return 0u;
}

void usbp_hw_wr32(uint64_t pa, uint32_t v)
{
    if (pa >= PCIE_RPI4_RC_BASE && pa < PCIE_RPI4_RC_BASE + PCIE_RPI4_RC_SIZE) {
        uint32_t off = (uint32_t)(pa - PCIE_RPI4_RC_BASE);
        if (off != PCIE_RPI4_SW_INIT_1 && (g_rc[PCIE_RPI4_SW_INIT_1 / 4u] & 2u)) {   /* A1.2 (i), FIRST */
            vio("a root-complex access at 0x%x with the bridge in reset", off);
            return;
        }
        if (off & 3u) { vio("an unaligned root-complex write 0x%x", off); return; }
        if (off == PCIE_RPI4_STATUS) return;
        if (off == PCIE_RPI4_SW_INIT_1) {
            int was = g_perst;
            if (g_guard_read && (v & 2u)) vio("SW_INIT_1 bit 1 set after the release");   /* A1.2 (ii) */
            if (!(v & 2u)) g_sw_cleared = 1;
            if (S.bridge_stuck && (g_rc[off / 4u] & 2u)) v |= 2u;   /* bit 1 ignores the clear */
            g_perst = (int)(v & 1u);
            if (was && !g_perst) g_perst_rel = g_t;
            if (!was && g_perst) g_link_up_at = 0u;
            g_rc[off / 4u] = v & 3u;
            return;
        }
        if (off == PCIE_RPI4_MDIO_ADDR) { g_mdio_addr = v; return; }
        if (off == PCIE_RPI4_MDIO_WR) {
            uint32_t r = g_mdio_addr & 0x1Fu;
            if (!S.mdio_timeout) {
                g_mdio[r] = v & 0xFFFFu;
                if (r == 2u && (v & 0xC000u) == 0xC000u) g_mdio[1] = (1u << 10) | (1u << 11);
            }
            return;
        }
        if (off >= PCIE_RPI4_EXT_CFG_DATA && off < PCIE_RPI4_EXT_CFG_DATA + 0x1000u) {
            if (!link_up()) { vio("a bus-1 access without link"); return; }
            if (g_rc[PCIE_RPI4_EXT_CFG_INDEX / 4u] != 0x00100000u) vio("EXT_CFG_INDEX is not bus 1");
            cfg1_wr(off - PCIE_RPI4_EXT_CFG_DATA, v);
            return;
        }
        if (S.rc_stuck_off != 0u && off == S.rc_stuck_off) v = (v & ~S.rc_stuck_bits) | (g_rc[off / 4u] & S.rc_stuck_bits);
        if (off == PCIE_RPI4_CFG_CMD) v = (v & 0x0000FFFFu) | 0x00100000u;   /* the Status half's bit 20 read-only 1 (C2 L7) */
        g_rc[off / 4u] = v;
        return;
    }
    if (pa >= PCIE_RPI4_OUT_CPU && pa < PCIE_RPI4_OUT_CPU + PCIE_RPI4_OUT_SIZE) {
        uint32_t off = (uint32_t)(pa - PCIE_RPI4_OUT_CPU);
        g_xb++;
        if (off & 3u) { vio("an unaligned XB access (0x%x)", off); return; }
        if (!link_up()) { vio("a bus-1 access without link"); return; }
        if (!g_ev_ok) vio("a write to XB before evidence");
        if (!xb_mapped()) { vio("an XB access with BAR0 or memory space not set"); return; }
        if (!g_fw) return;
        xb_wr(off, v);
        return;
    }
    vio("a write outside the path (0x%llx)", (unsigned long long)pa);
}

/* ---- the VideoCore's property interface ------------------------------------------------------------------------------------ */
int usbp_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out)
{
    if (S.isr_at_mbox) g_isr_a = 1;   /* an SError pending by L1 */
    if (g_mbox_n < 16u) { g_mbox_tag[g_mbox_n] = tag; g_mbox_req[g_mbox_n] = req_word; }
    g_mbox_n++;
    g_t += 150u;   /* the VideoCore's reply takes time */
    *code = 0x80000000u;
    if (tag == 0x00000001u) { *tag_word = 0x80000004u; *value_out = 0x6738A1B2u; return 1; }
    if (tag == 0x00010002u) { *tag_word = 0x80000004u; *value_out = 0x00A03115u; return 1; }
    if (tag == 0x00030058u) {
        char form = req_word == 0u ? 'A' : (req_word == 4u ? 'B' : '?');
        int rec = !(form == 'A' && S.unrecognised_a);
        if (value_in != 0x00100000u) vio("the notify's device address is 0x%x", value_in);
        if (form == '?') vio("a notify with request word %u", req_word);
        if (form == 'B') g_notified_b = 1;
        g_notified = 1;
        *tag_word = rec ? (0x80000000u | 4u) : req_word;
        *value_out = value_in;
        if (rec && S.fw_form == form && !g_fw) { g_fw = 1; g_fw_at = g_t; }
        if (rec) g_cfg_cmd = 0x146u;   /* the handler sets Memory Space, Bus Master, bits 6 and 8 (C2: L8 0x00100000, L9 0x00100146) */
        if (S.link_lost_after_notify) g_link_dead = 1;
        if (S.link_bounce && form == 'A') { g_bounce_from = g_t + 200u; g_bounce_to = g_t + 500u; }
        if (S.handler_base_limit && form == 'A') g_rc[PCIE_RPI4_BASE_LIMIT / 4u] ^= 0x00100000u;
        return 1;
    }
    vio("an unexpected tag 0x%x", tag);
    *tag_word = 0u;
    *value_out = 0u;
    return 1;
}

/* ---- the end-of-scenario rule (spec 11, revision 5 under A1.11 (a)): R/S = 0 if S8 was reached (the probe's own Command write), and
 * the device's Command = 0, at the end of every scenario that sent a notify, unless the link is down at the end. It REPLACES revision
 * 4's early return on !g_ever_cmd: g_ever_cmd is set only by the probe's own writes with bits 1-2, while the notify model sets g_cfg_cmd
 * directly, so the old return would let a FAIL before S8 leave the handler's 0x146 unseen (mutant K35; Gate 2 attempt 3 N-4). ---- */
int fake_end_check(char *why, size_t n)
{
    if (!g_notified) return 1;
    tick_state();
    if (g_ever_cmd && (c_usbcmd & 1u)) { snprintf(why, n, "R/S = 1 at the end"); return 0; }
    if ((g_cfg_cmd & 6u) != 0u && link_up()) { snprintf(why, n, "the device's Command = 0x%x at the end", g_cfg_cmd); return 0; }
    return 1;
}
